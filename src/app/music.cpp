#include "music.h"
#include <QCoreApplication>
#include <QDebug>
#include <QFileInfo>
#include <QPluginLoader>
#include <QSet>
#ifdef Q_OS_WIN
#include <QDir>
#include <QScopeGuard>
#include <qt_windows.h>
#endif

namespace {
QString enginePath() {
    // Theme directories contain data only. Never take a library path from a theme.
    const auto external = extensionDirectory() + "/plugins/" MINECRASH_AUDIO_FILE;
    if (QFileInfo::exists(external))
        return external;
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

Music::Music(const QString& requested, const QString& themeDefault) {
    select(requested, themeDefault);
}

QList<ThemeInfo> Music::choices() const {
    QList<ThemeInfo> result;
    if (!enabled() && !QFileInfo::exists(enginePath()))
        return result;

    QSet<QString> seen{QStringLiteral("none")};
    for (const auto& path : themeFiles("music")) {
        const auto file = readThemeFile(path);
        if (!file || seen.contains(file->info.id))
            continue;
        seen.insert(file->info.id);
        result.append(file->info);
    }
    // Keep the Off action reachable even if EXT was removed during playback.
    if (enabled() && !seen.contains(active_.id))
        result.append(active_);
    return result;
}

void Music::select(const QString& requested, const QString& themeDefault) {
    const auto& id = requested.isEmpty() ? themeDefault : requested;
    if (enabled() && id == active_.id)
        return;
    clear();
    if (id.isEmpty() || id == "none")
        return;

    const auto engineFile = enginePath();
    if (!QFileInfo::exists(engineFile)) {
        if (!requested.isEmpty())
            qWarning() << "Optional audio plugin not installed";
        return;
    }

    for (const auto& path : themeFiles("music")) {
        const auto file = readThemeFile(path);
        if (!file) {
            reportThemeError(file.error());
            continue;
        }
        if (file->info.id != id)
            continue;

        loader_ = std::make_unique<QPluginLoader>(engineFile);
#ifdef Q_OS_WIN
        // Qt loads plugins with LoadLibrary. Preload the portable audio runtime
        // with a scoped search path so its private DLLs can stay inside EXT.
        const auto runtime = QFileInfo(engineFile).dir().filePath("Qt6Multimedia.dll");
        HMODULE audio = nullptr;
        if (QFileInfo::exists(runtime)) {
            const auto path = QDir::toNativeSeparators(runtime).toStdWString();
            audio = LoadLibraryExW(path.c_str(), nullptr,
                                   LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR |
                                       LOAD_LIBRARY_SEARCH_APPLICATION_DIR |
                                       LOAD_LIBRARY_SEARCH_SYSTEM32);
            if (!audio) {
                qWarning() << "Cannot load EXT audio runtime:" << GetLastError();
                return;
            }
        }
        const auto release = qScopeGuard([audio] {
            if (audio)
                FreeLibrary(audio);
        });
#endif
        auto* plugin = loader_->instance();
        if (!plugin) {
            qWarning() << "Cannot load the optional audio plugin:" << loader_->errorString();
            clear();
            return;
        }
        auto* engine = qobject_cast<IMusicEngine*>(plugin);
        if (!engine) {
            qWarning() << "Incompatible audio plugin" << loader_->fileName();
            clear();
            return;
        }
        QString error;
        if (!engine->load(file->settings, error)) {
            qWarning() << "Cannot use music theme" << path << error;
            clear();
            return;
        }
        active_ = file->info;
        engine_ = engine;
        return;
    }
    if (!requested.isEmpty())
        qWarning() << "Music theme not found:" << id;
}

Music::~Music() { clear(); }

void Music::clear() {
    if (engine_)
        engine_->stop();
    engine_ = nullptr;
    active_ = {};
    if (loader_) {
        loader_->unload();
        loader_.reset();
    }
}

void Music::play(MusicEvent event) {
    if (engine_)
        engine_->play(event);
}

void Music::resetRound() {
    if (engine_)
        engine_->resetRound();
}
