#include "Sounds.h"

#include <QSoundEffect>
#include <QUrl>

namespace {

constexpr float kVolume = 0.5f;     // the original's starting volume, until the settings say otherwise

QString voice(cat::Animal animal)
{
    switch (animal) {
    case cat::Animal::cat: return QStringLiteral("voice-cat");
    case cat::Animal::fox: return QStringLiteral("voice-fox");
    case cat::Animal::bunny: return QStringLiteral("voice-bunny");
    case cat::Animal::bear: return QStringLiteral("voice-bear");
    case cat::Animal::dog: return QStringLiteral("voice-dog");
    case cat::Animal::picture: return QStringLiteral("voice-picture");
    }
    return {};
}

QString soundFor(cat::Act act, cat::Animal animal)
{
    switch (act) {
    case cat::Act::leftPaw:
    case cat::Act::bothPaws: return QStringLiteral("tap");
    case cat::Act::rightPaw: return QStringLiteral("tap2");
    case cat::Act::roll: return QStringLiteral("roll");
    case cat::Act::purr: return QStringLiteral("purr");
    case cat::Act::fall: return QStringLiteral("fall");
    case cat::Act::meow: return voice(animal);
    default: return {};
    }
}

} // namespace

Sounds::Sounds(QObject *parent) : QObject(parent)
{
    // Loaded up front: the first click must not wait for a file.
    QStringList names = {QStringLiteral("tap"), QStringLiteral("tap2"), QStringLiteral("roll"),
                         QStringLiteral("purr"), QStringLiteral("fall")};
    for (const cat::Animal animal : {cat::Animal::cat, cat::Animal::fox, cat::Animal::bunny,
                                     cat::Animal::bear, cat::Animal::dog, cat::Animal::picture})
        names << voice(animal);
    for (const QString &name : std::as_const(names)) {
        // Quick clicks overlap, so the taps have a few players each.
        for (int i = 0; i < (name.startsWith(u"tap") ? 3 : 1); ++i) {
            auto *player = new QSoundEffect(this);
            player->setSource(QUrl(QStringLiteral("qrc:/sounds/%1.wav").arg(name)));
            player->setVolume(kVolume);
            m_players[name] << player;
        }
    }
}

void Sounds::setVolume(float volume)
{
    for (const QList<QSoundEffect *> &players : std::as_const(m_players))
        for (QSoundEffect *player : players)
            player->setVolume(volume);
}

void Sounds::play(cat::Act act, cat::Animal animal)
{
    const QString name = soundFor(act, animal);
    if (name.isEmpty())
        return;
    if (!name.startsWith(u"tap")) {     // holding a volume key must not stutter
        QElapsedTimer &began = m_began[name];
        if (began.isValid() && began.elapsed() < 450)
            return;
        began.start();
    }
    const QList<QSoundEffect *> players = m_players.value(name);
    for (QSoundEffect *player : players) {
        if (!player->isPlaying()) {
            player->play();
            return;
        }
    }
    if (!players.isEmpty())
        players.first()->play();
}
