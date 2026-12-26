// The icon by the clock and its menu, like Tray in windows/Program.cs. Customizing is not there yet.
#pragma once

#include "Settings.h"

#include <QHash>
#include <QImage>
#include <QMenu>
#include <QObject>
#include <QSystemTrayIcon>

class Tray : public QObject
{
    Q_OBJECT

public:
    // `heads` has a picture of each built-in character, in the order of cat::builtinStyles().
    explicit Tray(const QList<QImage> &heads);

    // Brings the icon and the menu in line with the settings, and with whether the ball is out.
    void show(const Settings &settings, bool yarn);
    void say(const QString &message);

Q_SIGNALS:
    void toggled();
    void styleChosen(const QString &id);
    void toyChosen(const QString &name);
    void yarnChosen();              // throw it, or put it away
    void soundsChosen(bool on);
    void hideTypingChosen(bool on);
    void loginChosen(bool on);
    void quitChosen();

private:
    QMenu m_menu;
    QSystemTrayIcon m_icon;
    QHash<QString, QAction *> m_styles, m_toys;
    QAction *m_power = nullptr, *m_yarn = nullptr, *m_sounds = nullptr, *m_hideTyping = nullptr, *m_login = nullptr;
};
