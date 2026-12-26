// Tells when the system volume changes, so the cat can meow about it. windows/Native.cs reads it
// directly; here pactl says that something changed and wpctl says what the volume is now.
#pragma once

#include <QObject>
#include <QProcess>
#include <QTimer>

#include <optional>

class Volume : public QObject
{
    Q_OBJECT

public:
    explicit Volume(QObject *parent = nullptr);
    ~Volume() override;

Q_SIGNALS:
    void changed(float level);      // 0 to 1, and 0 when muted

private:
    void read();

    QProcess m_events;
    QTimer m_settle;                // one look for a burst of events
    std::optional<float> m_level;
};
