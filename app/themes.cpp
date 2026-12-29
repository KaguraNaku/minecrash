#include "themes.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <algorithm>
#include <charconv>
#include <initializer_list>
#include <optional>

namespace {
using Code = ThemeError::Code;
const ThemeInfo builtIn{QStringLiteral("default"), QStringLiteral("Default"), {}, {}};

struct ParsedTheme {
    ThemeInfo info;
    Theme theme;
};

bool readColor(const QJsonValue& value, QColor& target) {
    const auto text = value.toString();
    if (text.size() != 7 || !text.startsWith('#'))
        return false;

    const auto bytes = text.toLatin1();
    const auto end = bytes.constData() + bytes.size();
    unsigned rgb;
    const auto [ptr, error] = std::from_chars(bytes.constData() + 1, end, rgb, 16);
    if (error != std::errc{} || ptr != end)
        return false;
    target = QColor::fromRgb(rgb);
    return true;
}

struct ColorGroup {
    struct Field {
        const char* name;
        QColor& target;
    };

    QJsonObject object;
    QString prefix;
    std::optional<QString>& invalid;

    // Consume nested groups first so every remaining key must name a color.
    ColorGroup take(const QString& key) {
        const auto value = object.take(key);
        if (!invalid && !value.isUndefined() && !value.isObject())
            invalid = prefix + key;
        return {value.toObject(), prefix + key + '.', invalid};
    }

    void read(std::initializer_list<Field> fields) const {
        if (invalid)
            return;
        for (auto it = object.begin(); it != object.end(); ++it) {
            const auto key = it.key();
            const auto field = std::ranges::find_if(
                fields, [&](const Field& item) { return key == QLatin1String(item.name); });
            if (field == fields.end() || !readColor(it.value(), field->target)) {
                invalid = prefix + key;
                return;
            }
        }
    }
};

std::optional<QString> readPalette(const QJsonObject& object, Theme& theme) {
    std::optional<QString> invalid;
    ColorGroup root{object, {}, invalid};

    auto& w = theme.window;
    root.take("window").read({
        {"text", w.text},
        {"background", w.background},
        {"dimensions", w.dimensions},
        {"panel", w.panel},
        {"panelBorder", w.panelBorder},
        {"scrollTrack", w.scrollTrack},
        {"scrollHandle", w.scrollHandle},
        {"scrollHandleHover", w.scrollHandleHover},
        {"button", w.button},
        {"buttonText", w.buttonText},
        {"hover", w.hover},
        {"hoverText", w.hoverText},
        {"pressed", w.pressed},
        {"onAccent", w.onAccent},
        {"accentHover", w.accentHover},
        {"field", w.field},
        {"border", w.border},
        {"disabledText", w.disabledText},
        {"focus", w.focus},
        {"status", w.status},
        {"error", w.error},
        {"selection", w.selection},
        {"tooltip", w.tooltip},
        {"tooltipBorder", w.tooltipBorder},
    });

    auto& b = theme.board;
    auto board = root.take("board");
    const auto cover = [&](const QString& key, Theme::BoardStyle::Cover& colors) {
        board.take(key).read({
            {"top", colors.top},
            {"bottom", colors.bottom},
            {"border", colors.border},
        });
    };
    cover("covered", b.covered);
    cover("hovered", b.hovered);
    board.take("digits").read({
        {"1", b.digits[1]},
        {"2", b.digits[2]},
        {"3", b.digits[3]},
        {"4", b.digits[4]},
        {"5", b.digits[5]},
        {"6", b.digits[6]},
        {"7", b.digits[7]},
        {"8", b.digits[8]},
    });
    board.read({
        {"shadow", b.shadow},
        {"pressed", b.pressed},
        {"revealed", b.revealed},
        {"revealedHover", b.revealedHover},
        {"gridLine", b.gridLine},
        {"frame", b.frame},
        {"mine", b.mine},
        {"loss", b.loss},
        {"lossBorder", b.lossBorder},
        {"wrongFlag", b.wrongFlag},
        {"question", b.question},
        {"focus", b.focus},
    });

    auto& icons = theme.icons;
    root.take("icons").read({
        {"highlight", icons.highlight},
        {"flag", icons.flag},
        {"flagEdge", icons.flagEdge},
        {"features", icons.features},
        {"faceShadow", icons.faceShadow},
        {"faceTop", icons.faceTop},
        {"faceBottom", icons.faceBottom},
        {"cheek", icons.cheek},
    });
    root.read({{"accent", theme.accent}, {"ink", theme.ink}});
    return invalid;
}

std::expected<ParsedTheme, ThemeError> readTheme(const QString& path) {
    const auto fail = [&](Code code, const QString& field = {}) {
        return std::unexpected(ThemeError{code, path, field});
    };
    const QFileInfo info(path);
    if (!info.exists())
        return fail(Code::NotFound);
    QFile file(path);
    if (!info.isFile() || !file.open(QIODevice::ReadOnly))
        return fail(Code::ReadFailed);

    // Bound the memory used while inspecting each color-only manifest.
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

    ParsedTheme parsed;
    auto& meta = parsed.info;
    meta.id = object.take("id").toString().trimmed();
    meta.name = object.take("name").toString().trimmed();
    if (meta.id.isEmpty())
        return fail(Code::InvalidField, "id");
    if (meta.name.isEmpty())
        return fail(Code::InvalidField, "name");
    const auto author = object.take("author");
    const auto version = object.take("version");
    if (!author.isUndefined() && !author.isString())
        return fail(Code::InvalidField, "author");
    if (!version.isUndefined() && !version.isString())
        return fail(Code::InvalidField, "version");
    meta.author = author.toString();
    meta.version = version.toString();

    if (const auto field = readPalette(object, parsed.theme))
        return fail(Code::InvalidField, *field);
    return parsed;
}
} // namespace

Themes::Themes() : choices_{builtIn} {}

QList<ThemeError> Themes::refresh() {
    choices_ = {builtIn};
    paths_.clear();
    QList<ThemeError> errors;

    // The first valid definition wins. Prefer user themes over portable copies.
    const auto discover = [&](const QDir& root) {
        const auto entries = root.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        for (const auto& entry : entries) {
            const auto path = root.filePath(entry + "/theme.json");
            if (!QFileInfo::exists(path))
                continue;
            const auto parsed = readTheme(path);
            if (!parsed) {
                errors.append(parsed.error());
                continue;
            }
            const auto& meta = parsed->info;
            if (meta.id == builtIn.id || paths_.contains(meta.id)) {
                errors.append({Code::DuplicateId, path, "id"});
                continue;
            }
            choices_.append(meta);
            paths_.insert(meta.id, path);
        }
    };
    const auto data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (!data.isEmpty())
        discover(QDir(data + "/minecrash/themes"));
    discover(QDir(QCoreApplication::applicationDirPath() + "/themes"));
    return errors;
}

std::expected<Theme, ThemeError> Themes::load(const QString& id) const {
    if (id.isEmpty() || id == builtIn.id)
        return Theme{};
    const auto it = paths_.constFind(id);
    if (it == paths_.cend())
        return std::unexpected(ThemeError{Code::NotFound, {}, "id"});

    // A theme may have been edited or removed since the last refresh.
    const auto parsed = readTheme(it.value());
    if (!parsed)
        return std::unexpected(parsed.error());
    if (parsed->info.id != id)
        return std::unexpected(ThemeError{Code::InvalidField, it.value(), "id"});
    return parsed->theme;
}
