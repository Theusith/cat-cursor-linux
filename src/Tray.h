// The icon by the clock and its menu, like Tray in windows/Program.cs. Customizing and the ball of
// yarn are not there yet.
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

    void show(const Settings &settings);        // brings the icon and the menu in line with them
    void say(const QString &message);

Q_SIGNALS:
    void toggled();
    void styleChosen(const QString &id);
    void soundsChosen(bool on);
    void loginChosen(bool on);
    void quitChosen();

private:
    QMenu m_menu;
    QSystemTrayIcon m_icon;
    QHash<QString, QAction *> m_styles;
    QAction *m_power = nullptr, *m_sounds = nullptr, *m_login = nullptr;
};
