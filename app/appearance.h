#pragma once

#include "music.h"
#include "themes.h"
#include <QSettings>

// The window and minefield keep references to the same Theme throughout a round.
class Appearance {
public:
    Appearance(const QString& requestedTheme, const QString& requestedMusic);

    [[nodiscard]] const Theme& theme() const { return theme_; }
    [[nodiscard]] const QString& themeId() const { return themeId_; }
    [[nodiscard]] const QString& musicPreference() const { return musicPreference_; }
    [[nodiscard]] Music& music() { return music_; }
    const QList<ThemeInfo>& refreshThemes();
    [[nodiscard]] bool selectTheme(const QString& id);
    [[nodiscard]] bool selectMusic(const QString& id);

private:
    bool loadTheme(const QString& id);

    QSettings settings_;
    Themes themes_;
    Theme theme_;
    QString themeId_ = QStringLiteral("default");
    QString musicPreference_;
    Music music_;
};
