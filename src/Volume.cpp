#include "Volume.h"

#include "Child.h"

#include <cmath>

namespace {

// Both tools write numbers and words that are read below, so no translation.
QProcessEnvironment plainLanguage()
{
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    return environment;
}

} // namespace

Volume::Volume(QObject *parent) : QObject(parent)
{
    m_settle.setSingleShot(true);
    m_settle.setInterval(100);
    connect(&m_settle, &QTimer::timeout, this, &Volume::read);
    connect(&m_events, &QProcess::readyReadStandardOutput, this, [this] {
        const QByteArray news = m_events.readAllStandardOutput();
        if ((news.contains("on sink #") || news.contains("on server")) && !m_settle.isActive())
            m_settle.start();
    });
    cleanSignals(m_events, true);
    m_events.setProcessEnvironment(plainLanguage());
    m_events.start(QStringLiteral("pactl"), {QStringLiteral("subscribe")});
    read();                         // what it is now, to notice the first change
}

Volume::~Volume()
{
    m_events.disconnect(this);
    m_events.terminate();
    m_events.waitForFinished(1000);
}

void Volume::read()
{
    auto *ask = new QProcess(this);
    connect(ask, &QProcess::finished, this, [this, ask](int code) {
        ask->deleteLater();
        // "Volume: 0.40" or "Volume: 0.40 [MUTED]"
        const QByteArrayList words = ask->readAllStandardOutput().trimmed().split(' ');
        if (code != 0 || words.size() < 2)
            return;
        const float level = words.contains("[MUTED]") ? 0 : words[1].toFloat();
        const bool news = m_level && std::abs(level - *m_level) > 0.004f;
        m_level = level;
        if (news)
            Q_EMIT changed(level);
    });
    cleanSignals(*ask);
    ask->setProcessEnvironment(plainLanguage());
    ask->start(QStringLiteral("wpctl"), {QStringLiteral("get-volume"), QStringLiteral("@DEFAULT_AUDIO_SINK@")});
}
