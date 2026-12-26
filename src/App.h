// The program while it runs: the icon by the clock, the shortcut, the settings, and the cat when
// it is on.
#pragma once

#include "KWinScript.h"
#include "Session.h"
#include "Settings.h"
#include "Sounds.h"
#include "Tray.h"

#include <memory>

class App : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "local.catcursor")

public:
    // Asked for on the command line; it wins over the settings until something else is chosen.
    struct Asked {
        QString style, pointer;
        double size = 0;
    };

    explicit App(const Asked &asked);

    bool start(QString *error);

public Q_SLOTS:
    Q_SCRIPTABLE void Toggle();     // also called by the shortcut

private:
    bool turnOn(QString *error);
    Settings now() const;           // the settings as they are in effect
    const cat::Style &style() const;
    void refresh() { m_tray.show(now(), m_session && m_session->hasYarn()); }

    Asked m_asked;
    Settings m_settings;
    Sounds m_sounds;
    Tray m_tray;
    KWinScript m_shortcut;
    std::unique_ptr<Session> m_session;     // last, so that it goes first
};
