#include "theme_file.h"
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QStandardPaths>
#include <utility>

using Code = ThemeError::Code;

QString extensionDirectory() {
    auto dir = QCoreApplication::applicationDirPath();
#ifdef Q_OS_MACOS
    dir += "/../../.."; // Leave the signed .app bundle intact.
#elif defined(Q_OS_LINUX)
    // Only trust AppImage's location when this process runs inside that mount.
    const auto mount = qEnvironmentVariable("APPDIR");
    const QFileInfo image(qEnvironmentVariable("APPIMAGE"));
    if (!mount.isEmpty() && image.isAbsolute() && QDir(mount + "/usr/bin") == QDir(dir))
        dir = image.absolutePath();
#endif
    return QDir::cleanPath(dir + "/minecrash-ext");
}

QStringList themeFiles(const QString& category) {
    QStringList files;
    const auto discover = [&](const QDir& root) {
        const auto entries = root.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        for (const auto& entry : entries) {
            const auto path = root.filePath(entry + "/theme.json");
            if (QFileInfo::exists(path))
                files.append(path);
        }
    };
    const auto data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (!data.isEmpty())
        discover(QDir(data + "/minecrash/" + category));
    const auto appDir = QCoreApplication::applicationDirPath();
    discover(QDir(extensionDirectory() + '/' + category));
    discover(QDir(appDir + '/' + category));
#ifdef Q_OS_MACOS
    discover(QDir(appDir + "/../Resources/" + category));
#elif defined(MINECRASH_DATA_DIR)
    discover(QDir(appDir + '/' + MINECRASH_DATA_DIR + '/' + category));
#endif
    return files;
}

std::expected<ThemeFile, ThemeError> readThemeFile(const QString& path) {
    const auto fail = [&](Code code, const QString& field = {}) {
        return std::unexpected(ThemeError{code, path, field});
    };
    const QFileInfo info(path);
    if (!info.exists())
        return fail(Code::NotFound);
    QFile file(path);
    if (!info.isFile() || !file.open(QIODevice::ReadOnly))
        return fail(Code::ReadFailed);

    constexpr qint64 maxBytes = 64 * 1024;
    const auto data = file.read(maxBytes + 1);
    if (file.error() != QFileDevice::NoError || data.size() > maxBytes)
        return fail(Code::ReadFailed);
    const auto document = QJsonDocument::fromJson(data);
    if (document.isNull())
        return fail(Code::InvalidJson);
    if (!document.isObject())
        return fail(Code::InvalidField, "$");

    auto object = document.object();
    const auto format = object.take("formatVersion");
    if (format.toInt() <= 0)
        return fail(Code::InvalidField, "formatVersion");
    if (format.toInt() != 1)
        return fail(Code::UnsupportedVersion, "formatVersion");

    ThemeFile parsed;
    auto& meta = parsed.info;
    meta.id = object.take("id").toString().trimmed();
    meta.name = object.take("name").toString().trimmed();
    if (meta.id.isEmpty())
        return fail(Code::InvalidField, "id");
    if (meta.name.isEmpty())
        return fail(Code::InvalidField, "name");
    const auto author = object.take("author");
    const auto version = object.take("version");
    const auto source = object.take("source");
    if (!author.isUndefined() && !author.isString())
        return fail(Code::InvalidField, "author");
    if (!version.isUndefined() && !version.isString())
        return fail(Code::InvalidField, "version");
    if (!source.isUndefined() && !source.isString())
        return fail(Code::InvalidField, "source");
    meta.source = source.toString();
    meta.author = author.toString();
    meta.version = version.toString();

    parsed.settings = std::move(object);
    return parsed;
}

void reportThemeError(const ThemeError& error) {
    using enum ThemeError::Code;
    auto log = qWarning();
    switch (error.code) {
    case NotFound:
        log << "Theme not found";
        break;
    case ReadFailed:
        log << "Cannot read theme (64 KiB maximum)";
        break;
    case InvalidJson:
        log << "Invalid theme JSON";
        break;
    case InvalidField:
        log << "Invalid theme field";
        break;
    case UnsupportedVersion:
        log << "Unsupported theme format";
        break;
    case DuplicateId:
        log << "Duplicate theme ID";
        break;
    }
    if (!error.file.isEmpty())
        log << error.file;
    if (!error.field.isEmpty())
        log << error.field;
}
