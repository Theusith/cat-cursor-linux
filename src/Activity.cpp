#include "Activity.h"

#include "ext-idle-notify-v1-client-protocol.h"

#include <QGuiApplication>

#include <algorithm>
#include <cstring>

Activity::~Activity()
{
    if (m_notification)
        ext_idle_notification_v1_destroy(m_notification);
    if (m_notifier)
        ext_idle_notifier_v1_destroy(m_notifier);
    if (m_registry)
        wl_registry_destroy(m_registry);
}

void Activity::found(void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t version)
{
    auto *self = static_cast<Activity *>(data);
    if (std::strcmp(interface, ext_idle_notifier_v1_interface.name) == 0 && !self->m_notifier)
        self->m_notifier = static_cast<ext_idle_notifier_v1 *>(
            wl_registry_bind(registry, name, &ext_idle_notifier_v1_interface, std::min(version, 2u)));
}

bool Activity::start(int quietMs)
{
    auto *wayland = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    if (!wayland || !wayland->seat())
        return false;
    static const wl_registry_listener registry = {&Activity::found, [](void *, wl_registry *, uint32_t) {}};
    m_registry = wl_display_get_registry(wayland->display());
    wl_registry_add_listener(m_registry, &registry, this);
    wl_display_roundtrip(wayland->display());
    if (!m_notifier)
        return false;

    // The "input" kind ignores programs that keep the screen awake, such as video players.
    m_notification = ext_idle_notifier_v1_get_version(m_notifier) >= 2
        ? ext_idle_notifier_v1_get_input_idle_notification(m_notifier, uint32_t(quietMs), wayland->seat())
        : ext_idle_notifier_v1_get_idle_notification(m_notifier, uint32_t(quietMs), wayland->seat());
    static const ext_idle_notification_v1_listener idle = {
        [](void *data, ext_idle_notification_v1 *) { Q_EMIT static_cast<Activity *>(data)->changed(false); },
        [](void *data, ext_idle_notification_v1 *) { Q_EMIT static_cast<Activity *>(data)->changed(true); },
    };
    ext_idle_notification_v1_add_listener(m_notification, &idle, this);
    wl_display_flush(wayland->display());
    return true;
}
