// The program while it runs: the icon by the clock, the shortcut, the settings and their window,
// and the cat when it is on.
#pragma once

#include "KWinScript.h"
#include "Model.h"
#include "Session.h"
#include "Sounds.h"
#include "Still.h"
#include "Tray.h"
#include "ui/Studio.h"

#include <QTimer>

#include <memory>

class App : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "local.catcursor")

public:
    explicit App(const Model::Asked &asked);

    bool start(QString *error);

public Q_SLOTS:
    Q_SCRIPTABLE void Toggle();             // also called by the shortcut
    Q_SCRIPTABLE void ShowSettings();       // also called by a second start of the program

private:
    bool turnOn(QString *error);
    void apply();               // brings the cat, the sounds and the menu in line with the settings
    void refresh();             // the menu only
    QTimer m_later;             // for the menu: once a slider has stopped
    void play(cat::Act act);    // the sound of a move

    Model m_model;
    Still m_still;
    Sounds m_sounds;
    Tray m_tray;
    KWinScript m_shortcut;
    std::unique_ptr<Studio> m_studio;
    std::unique_ptr<Session> m_session;     // last, so that it goes first
};
