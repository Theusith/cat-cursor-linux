#include "MouseEars.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QDir>
#include <QFile>
#include <QSocketNotifier>

#include <cerrno>
#include <fcntl.h>
#include <initializer_list>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace {

// A capability list in sysfs: hexadecimal words, the highest first.
QList<quint64> capabilities(const QString &path)
{
    QFile file(path);
    QList<quint64> words;
    if (file.open(QIODevice::ReadOnly))
        for (const QByteArray &word : file.readAll().trimmed().split(' '))
            words.prepend(word.toULongLong(nullptr, 16));
    return words;
}

bool has(const QList<quint64> &words, int bit)
{
    return bit / 64 < words.size() && ((words[bit / 64] >> (bit % 64)) & 1);
}

// Tells the kernel which codes of one event type this reader wants. Type 0 lists the types.
bool allow(int fd, unsigned type, std::initializer_list<int> codes)
{
    unsigned char bits[KEY_CNT / 8] = {};
    for (int code : codes)
        bits[code / 8] |= 1 << (code % 8);
    input_mask mask = {};
    mask.type = type;
    mask.codes_size = sizeof bits;
    mask.codes_ptr = reinterpret_cast<__u64>(bits);
    return ioctl(fd, EVIOCSMASK, &mask) == 0;
}

bool onlyButtonsAndWheel(int fd)
{
    return allow(fd, EV_KEY, {BTN_LEFT, BTN_RIGHT, BTN_MIDDLE})
        && allow(fd, EV_REL, {REL_WHEEL, REL_HWHEEL, REL_WHEEL_HI_RES, REL_HWHEEL_HI_RES})
        && allow(fd, 0, {EV_SYN, EV_KEY, EV_REL});
}

// KDE applies "left-handed" after the device, so it has to be asked.
bool isLeftHanded(const QString &node)
{
    QDBusMessage call = QDBusMessage::createMethodCall(QStringLiteral("org.kde.KWin"),
                                                       QStringLiteral("/org/kde/KWin/InputDevice/") + node,
                                                       QStringLiteral("org.freedesktop.DBus.Properties"),
                                                       QStringLiteral("Get"));
    call << QStringLiteral("org.kde.KWin.InputDevice") << QStringLiteral("leftHanded");
    const QDBusMessage reply = QDBusConnection::sessionBus().call(call, QDBus::Block, 200);
    return reply.type() == QDBusMessage::ReplyMessage && reply.arguments().value(0).value<QDBusVariant>().variant().toBool();
}

} // namespace

MouseEars::MouseEars(QObject *parent) : QObject(parent)
{
    connect(&m_rescan, &QTimer::timeout, this, &MouseEars::scan);
}

MouseEars::~MouseEars()
{
    for (const Device &device : std::as_const(m_devices))
        close(device.fd);
}

void MouseEars::start()
{
    scan();
    m_rescan.start(3000);       // mice come and go
}

QStringList MouseEars::names() const
{
    QStringList names;
    for (const Device &device : m_devices)
        names << device.name;
    names.sort();
    return names;
}

void MouseEars::scan()
{
    const QString sys = QStringLiteral("/sys/class/input/");
    for (const QString &node : QDir(sys).entryList({QStringLiteral("event*")}, QDir::Dirs)) {
        if (m_devices.contains(node)) {
            m_devices[node].leftHanded = isLeftHanded(node);
            continue;
        }
        // Decided from sysfs, so that nothing but a mouse is even opened.
        const QString about = sys + node + QStringLiteral("/device/");
        const QList<quint64> rel = capabilities(about + QStringLiteral("capabilities/rel"));
        if (!has(rel, REL_X) || !has(capabilities(about + QStringLiteral("capabilities/key")), BTN_LEFT))
            continue;
        const int fd = open(QFile::encodeName(QStringLiteral("/dev/input/") + node).constData(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0)
            continue;           // not allowed
        if (!onlyButtonsAndWheel(fd)) {
            close(fd);          // better deaf than hearing more than asked for
            continue;
        }
        QFile name(about + QStringLiteral("name"));
        listen(node, fd, name.open(QIODevice::ReadOnly) ? QString::fromUtf8(name.readAll().trimmed()) : node,
               rel.value(0), isLeftHanded(node));
    }
}

void MouseEars::listen(const QString &id, int fd, const QString &name, quint64 rel, bool leftHanded)
{
    auto *notifier = new QSocketNotifier(fd, QSocketNotifier::Read, this);
    connect(notifier, &QSocketNotifier::activated, this, [this, id] { read(id); });
    m_devices.insert(id, {fd, notifier, name, rel, leftHanded, 0});
}

void MouseEars::read(const QString &id)
{
    input_event events[64];
    for (;;) {
        const auto found = m_devices.find(id);
        if (found == m_devices.end())
            return;
        Device &device = *found;
        const ssize_t got = ::read(device.fd, events, sizeof events);
        if (got <= 0) {
            if (got == 0 || (errno != EAGAIN && errno != EINTR))
                drop(id);       // unplugged
            return;
        }
        for (size_t i = 0; i < size_t(got) / sizeof(input_event); ++i) {
            const input_event &e = events[i];
            if (e.type == EV_SYN && e.code == SYN_DROPPED) {
                // Something was lost: ask which buttons are down now.
                unsigned char keys[KEY_CNT / 8] = {};
                if (ioctl(device.fd, EVIOCGKEY(sizeof keys), keys) >= 0) {
                    const auto isDown = [&](int code) { return (keys[code / 8] >> (code % 8)) & 1; };
                    device.down = isDown(device.leftHanded ? BTN_RIGHT : BTN_LEFT) << Left
                                | isDown(device.leftHanded ? BTN_LEFT : BTN_RIGHT) << Right
                                | isDown(BTN_MIDDLE) << Middle;
                    tellHeld();
                }
            } else if (e.type == EV_KEY && (e.code == BTN_LEFT || e.code == BTN_RIGHT || e.code == BTN_MIDDLE)) {
                Button button = e.code == BTN_MIDDLE ? Middle
                              : (e.code == BTN_LEFT) != device.leftHanded ? Left : Right;
                if (e.value == 1) {
                    device.down |= 1u << button;
                    tellHeld();
                    Q_EMIT pressed(button);
                } else if (e.value == 0) {
                    device.down &= ~(1u << button);
                    tellHeld();
                }
            } else if (e.type == EV_REL) {
                // Where there is a fine-grained wheel, the plain events repeat it.
                const bool fine = device.rel & (quint64(1) << (e.code == REL_WHEEL ? REL_WHEEL_HI_RES : REL_HWHEEL_HI_RES));
                if (e.code == REL_WHEEL_HI_RES || e.code == REL_HWHEEL_HI_RES)
                    Q_EMIT scrolled(e.value / 120.0);
                else if ((e.code == REL_WHEEL || e.code == REL_HWHEEL) && !fine)
                    Q_EMIT scrolled(e.value);
            }
        }
    }
}

void MouseEars::drop(const QString &id)
{
    const Device device = m_devices.take(id);
    device.notifier->setEnabled(false);
    device.notifier->deleteLater();
    close(device.fd);
    tellHeld();                 // it can no longer let go of a button
}

void MouseEars::tellHeld()
{
    unsigned down = 0;
    for (const Device &device : std::as_const(m_devices))
        down |= device.down;
    if (down == m_down)
        return;
    m_down = down;
    Q_EMIT held(down & (1u << Left), down & (1u << Right), down & (1u << Middle));
}
