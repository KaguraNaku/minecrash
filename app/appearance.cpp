#include "appearance.h"
#include <utility>

namespace {
const QString themeKey = QStringLiteral("ui/theme");
const QString musicKey = QStringLiteral("ui/music");
} // namespace

Appearance::Appearance(const QString& requestedTheme, const QString& requestedMusic)
    : settings_(QStringLiteral("Minesweeper"), QStringLiteral("minesweeper")) {
    // Command-line overrides last for this launch only. Only menu choices are saved.
    const auto id =
        requestedTheme.isEmpty() ? settings_.value(themeKey).toString() : requestedTheme;
    if (!id.isEmpty() && id != themeId_) {
        refreshThemes();
        loadTheme(id);
    }

    musicPreference_ =
        requestedMusic.isEmpty() ? settings_.value(musicKey).toString() : requestedMusic;
    music_.select(musicPreference_, theme_.musicId);
    if (!musicPreference_.isEmpty() && musicPreference_ != "none" && !music_.enabled()) {
        // A missing saved pack falls back to the theme. An explicit override stays silent.
        if (requestedMusic.isEmpty()) {
            musicPreference_.clear();
            music_.select({}, theme_.musicId);
        } else {
            musicPreference_ = QStringLiteral("none");
        }
    }
}

const QList<ThemeInfo>& Appearance::refreshThemes() {
    for (const auto& error : themes_.refresh())
        reportThemeError(error);
    return themes_.choices();
}

bool Appearance::loadTheme(const QString& id) {
    auto loaded = themes_.load(id);
    if (!loaded) {
        reportThemeError(loaded.error());
        return false;
    }
    theme_ = std::move(*loaded);
    themeId_ = id;
    return true;
}

bool Appearance::selectTheme(const QString& id) {
    if (id != themeId_ && !loadTheme(id))
        return false;
    if (musicPreference_.isEmpty())
        music_.select({}, theme_.musicId);
    settings_.setValue(themeKey, themeId_);
    settings_.sync();
    return true;
}

bool Appearance::selectMusic(const QString& id) {
    music_.select(id, theme_.musicId);
    if (!id.isEmpty() && id != "none" && !music_.enabled()) {
        music_.select(musicPreference_, theme_.musicId);
        return false;
    }
    musicPreference_ = id;
    if (id.isEmpty())
        settings_.remove(musicKey);
    else
        settings_.setValue(musicKey, id);
    settings_.sync();
    return true;
}
