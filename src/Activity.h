#pragma once

#include <QObject>

#include <cstdint>

struct ext_idle_notification_v1;
struct ext_idle_notifier_v1;
struct wl_registry;

// Says whether somebody is using the mouse or the keyboard, without reading either: the compositor
// only tells that there was input, not what it was (the ext-idle-notify protocol). Takes the place
// of GetLastInputInfo in windows/Overlay.cs.
class Activity : public QObject
{
    Q_OBJECT

public:
    ~Activity() override;

    // False if the compositor does not offer it.
    bool start(int quietMs);

Q_SIGNALS:
    void changed(bool active);      // true at the first input; false after quietMs without any

private:
    static void found(void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t version);

    wl_registry *m_registry = nullptr;
    ext_idle_notifier_v1 *m_notifier = nullptr;
    ext_idle_notification_v1 *m_notification = nullptr;
};
