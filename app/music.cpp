#include "music.h"
#include "theme_file.h"
#include <QCoreApplication>
#include <QDebug>
#include <QFileInfo>
#include <QPluginLoader>

namespace {
QString enginePath() {
    // Theme directories contain data only. Never take a library path from a theme.
    const auto dir = QCoreApplication::applicationDirPath();
#ifdef Q_OS_MACOS
    return dir + "/../PlugIns/" MINECRASH_AUDIO_FILE;
#else
    const auto portable = dir + "/plugins/" MINECRASH_AUDIO_FILE;
#ifdef MINECRASH_PLUGIN_DIR
    if (!QFileInfo::exists(portable))
        return dir + '/' + MINECRASH_PLUGIN_DIR "/" MINECRASH_AUDIO_FILE;
#endif
    return portable;
#endif
}
} // namespace

Music::Music(const QString& id) {
    if (id.isEmpty() || id == "none")
        return;

    for (const auto& path : themeFiles("music")) {
        const auto file = readThemeFile(path);
        if (!file) {
            reportThemeError(file.error());
            continue;
        }
        if (file->info.id != id)
            continue;

        loader_ = std::make_unique<QPluginLoader>(enginePath());
        auto* plugin = loader_->instance();
        if (!plugin) {
            qWarning() << "Cannot load the optional audio plugin:" << loader_->errorString();
            return;
        }
        auto* engine = qobject_cast<IMusicEngine*>(plugin);
        if (!engine) {
            qWarning() << "Incompatible audio plugin" << loader_->fileName();
            return;
        }
        QString error;
        if (!engine->load(file->settings, error)) {
            qWarning() << "Cannot use music theme" << path << error;
            return;
        }
        engine_ = engine;
        return;
    }
    qWarning() << "Music theme not found:" << id;
}

Music::~Music() {
    if (engine_)
        engine_->stop();
    if (loader_)
        loader_->unload();
}

void Music::play(MusicEvent event) {
    if (engine_)
        engine_->play(event);
}

void Music::resetRound() {
    if (engine_)
        engine_->resetRound();
}
