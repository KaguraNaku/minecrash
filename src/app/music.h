#pragma once

#include "music_engine.h"
#include "theme_file.h"
#include <memory>

class QPluginLoader;

class Music {
public:
    Music(const QString& requested = {}, const QString& themeDefault = {});
    ~Music();

    // Discover the available scores without loading the plugin or opening an audio device.
    [[nodiscard]] QList<ThemeInfo> choices() const;
    void select(const QString& requested, const QString& themeDefault);
    [[nodiscard]] bool enabled() const { return engine_ != nullptr; }
    void play(MusicEvent event);
    void resetRound();

private:
    void clear();

    ThemeInfo active_;
    std::unique_ptr<QPluginLoader> loader_;
    IMusicEngine* engine_ = nullptr;
};
