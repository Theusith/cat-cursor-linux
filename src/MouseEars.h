// Hears clicks and scrolling anywhere on the screen, straight from the mouse devices: KWin gives
// neither to programs. Takes the place of Ears in windows/Overlay.cs. The kernel is asked for the
// three buttons and the wheel only, so keys and movement never reach this program.
#pragma once

#include <QHash>
#include <QObject>
#include <QStringList>
#include <QTimer>

class QSocketNotifier;

class MouseEars : public QObject
{
    Q_OBJECT

public:
    enum Button { Left, Right, Middle };

    explicit MouseEars(QObject *parent = nullptr);
    ~MouseEars() override;

    void start();               // opens every mouse there is, and keeps looking for new ones
    QStringList names() const;  // of the mice being heard

    // Reads input_event records from fd, which it closes when done. rel has a bit for every
    // relative axis the device has. Used by start(), and by the tests with a pipe.
    void listen(const QString &id, int fd, const QString &name, quint64 rel, bool leftHanded);

Q_SIGNALS:
    void pressed(MouseEars::Button button);             // after held() already shows it
    void held(bool left, bool right, bool middle);
    void scrolled(double notches);                      // up and right are positive, as on Windows

private:
    struct Device {
        int fd = -1;
        QSocketNotifier *notifier = nullptr;
        QString name;
        quint64 rel = 0;
        bool leftHanded = false;
        unsigned down = 0;      // a bit per Button
    };

    void scan();
    void read(const QString &id);
    void drop(const QString &id);
    void tellHeld();

    QHash<QString, Device> m_devices;
    QTimer m_rescan;
    unsigned m_down = 0;
};
