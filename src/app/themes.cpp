#include "themes.h"
#include <QDir>
#include <QFileInfo>
#include <QImageReader>
#include <QJsonObject>
#include <QRegularExpression>
#include <algorithm>
#include <charconv>
#include <initializer_list>
#include <optional>

namespace {
using Code = ThemeError::Code;
const ThemeInfo builtIn{QStringLiteral("default"), QStringLiteral("Default"), {}, {}, {}};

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

enum class ReadMode { Discover, Load };

std::optional<QString> readArtwork(const QJsonObject& artwork, const QDir& dir, Theme& theme,
                                   ReadMode mode) {
    using enum Art::Symbol;
    static const QHash<QString, Art::Symbol> symbols{
        {"logo", Logo},   {"mine", Mine},           {"flag", Flag},   {"question", Question},
        {"smile", Smile}, {"surprised", Surprised}, {"won", Won},     {"lost", Lost},
        {"clock", Clock}, {"restart", Restart},     {"globe", Globe}, {"palette", Palette},
    };
    static const QRegularExpression filename(QStringLiteral(R"(\A[\w-]{1,64}\.png\z)"));
    QHash<QString, QIcon> images;
    for (auto it = artwork.constBegin(); it != artwork.constEnd(); ++it) {
        const auto key = it.key();
        const auto name = it.value().toString();
        const auto field = "artwork." + key;
        if (!symbols.contains(key) || !filename.match(name).hasMatch())
            return field;
        // Discovery should never decode every installed theme's images.
        if (mode == ReadMode::Discover)
            continue;
        if (!images.contains(name)) {
            const QFileInfo file(dir, name);
            if (!file.isFile() || file.isSymLink() || file.size() > 512 * 1024)
                return field;
            QImageReader reader(file.filePath(), "png");
            reader.setAutoDetectImageFormat(false);
            const auto size = reader.size();
            if (size.isEmpty() || size.width() != size.height() || size.width() > 256)
                return field;
            const auto image = reader.read();
            if (image.isNull())
                return field;
            images.insert(name, QIcon(QPixmap::fromImage(image)));
        }
        theme.artwork.insert(symbols.value(key), images.value(name));
    }
    return std::nullopt;
}

std::expected<ParsedTheme, ThemeError> readTheme(const QString& path, ReadMode mode) {
    auto file = readThemeFile(path);
    if (!file)
        return std::unexpected(file.error());

    const auto invalid = [&](const QString& field) {
        return std::unexpected(ThemeError{Code::InvalidField, path, field});
    };
    ParsedTheme parsed{file->info, {}};
    const auto music = file->settings.take("music");
    if (!music.isUndefined() && music.toString().trimmed().isEmpty())
        return invalid("music");
    parsed.theme.musicId = music.toString().trimmed();

    const auto artwork = file->settings.take("artwork");
    if (!artwork.isUndefined()) {
        if (!artwork.isObject())
            return invalid("artwork");
        if (auto field = readArtwork(artwork.toObject(), QFileInfo(path).dir(), parsed.theme, mode))
            return invalid(*field);
    }
    if (auto field = readPalette(file->settings, parsed.theme))
        return invalid(*field);
    return parsed;
}
} // namespace

Themes::Themes() : choices_{builtIn} {}

QList<ThemeError> Themes::refresh() {
    choices_ = {builtIn};
    paths_.clear();
    QList<ThemeError> errors;

    // The first valid definition wins. Prefer user themes over portable copies.
    for (const auto& path : themeFiles("themes")) {
        const auto parsed = readTheme(path, ReadMode::Discover);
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
    return errors;
}

std::expected<Theme, ThemeError> Themes::load(const QString& id) const {
    if (id.isEmpty() || id == builtIn.id)
        return Theme{};
    const auto it = paths_.constFind(id);
    if (it == paths_.cend())
        return std::unexpected(ThemeError{Code::NotFound, {}, "id"});

    // A theme may have been edited or removed since the last refresh.
    const auto parsed = readTheme(it.value(), ReadMode::Load);
    if (!parsed)
        return std::unexpected(parsed.error());
    if (parsed->info.id != id)
        return std::unexpected(ThemeError{Code::InvalidField, it.value(), "id"});
    return parsed->theme;
}
