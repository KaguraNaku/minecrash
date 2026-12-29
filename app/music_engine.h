#pragma once

#include <QJsonObject>
#include <QtPlugin>

struct MusicEvent {
    // Each activation is one event. Click covers actions without a safe reveal.
    enum class Kind : quint8 { Number, Zero, Chord, Click };
    Kind kind;
    quint8 number = 0;
};

// Shared with the optional plugin. Keep the host independent of Qt Multimedia.
class IMusicEngine {
public:
    virtual ~IMusicEngine() = default;
    virtual bool load(const QJsonObject& settings, QString& error) = 0;
    virtual void play(MusicEvent event) = 0;
    virtual void resetRound() = 0;
    virtual void stop() = 0;
};

#define MINECRASH_MUSIC_IID "org.minecrash.IMusicEngine/2.0"
Q_DECLARE_INTERFACE(IMusicEngine, MINECRASH_MUSIC_IID)
