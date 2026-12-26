// Short sounds for what the cat does. Port of windows/Sounds.cs; the files are the original ones.
#pragma once

#include "core/Pose.h"
#include "core/Style.h"

#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QObject>

class QSoundEffect;

class Sounds : public QObject
{
    Q_OBJECT

public:
    explicit Sounds(QObject *parent = nullptr);
    void play(cat::Act act, cat::Animal animal);    // nothing for the quiet moves
    void setVolume(float volume);                   // 0 to 1

private:
    QHash<QString, QList<QSoundEffect *>> m_players;
    QHash<QString, QElapsedTimer> m_began;
};
