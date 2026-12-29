#pragma once

#include <QJsonObject>
#include <QStringList>
#include <expected>

struct ThemeInfo {
    QString id;
    QString name;
    QString author;
    QString version;
    QString source;
};

struct ThemeError {
    enum class Code {
        NotFound,
        ReadFailed,
        InvalidJson,
        InvalidField,
        UnsupportedVersion,
        DuplicateId
    };

    Code code;
    QString file;
    QString field;
};

struct ThemeFile {
    ThemeInfo info;
    QJsonObject settings;
};

// Portable EXT lives beside the executable, .app or AppImage.
[[nodiscard]] QString extensionDirectory();
[[nodiscard]] QStringList themeFiles(const QString& category);
[[nodiscard]] std::expected<ThemeFile, ThemeError> readThemeFile(const QString& path);
void reportThemeError(const ThemeError& error);
