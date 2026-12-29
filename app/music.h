#pragma once

#include "music_engine.h"
#include <memory>

class QPluginLoader;

class Music {
public:
    Music(const QString& requested, const QString& themeDefault);
    ~Music();

    [[nodiscard]] bool enabled() const { return engine_ != nullptr; }
    void play(MusicEvent event);
    void resetRound();

private:
    std::unique_ptr<QPluginLoader> loader_;
    IMusicEngine* engine_ = nullptr;
};
