// The icon by the clock and its menu, like Tray in windows/Program.cs.
#pragma once

#include "Settings.h"
#include "core/Style.h"

#include <QHash>
#include <QImage>
#include <QActionGroup>
#include <QByteArray>
#include <QMenu>
#include <QObject>
#include <QSystemTrayIcon>

#include <functional>
#include <vector>

class Tray : public QObject
{
    Q_OBJECT

public:
    // `head` draws the picture of a character for the icon and the menu.
    explicit Tray(std::function<QImage(const cat::Style &)> head);

    // Brings the icon and the menu in line with the settings, the characters there are, and
    // whether the ball is out. `on` is whether the cat is on the screen.
    void show(const Settings &settings, const std::vector<cat::Style> &styles, bool on, bool yarn);
    void say(const QString &message);

Q_SIGNALS:
    void toggled();
    void customizeChosen();
    void styleChosen(const QString &id);
    void toyChosen(const QString &name);
    void yarnChosen();              // throw it, or put it away
    void soundsChosen(bool on);
    void hideTypingChosen(bool on);
    void loginChosen(bool on);
    void quitChosen();

private:
    void listStyles(const std::vector<cat::Style> &styles);

    std::function<QImage(const cat::Style &)> m_head;
    QHash<QByteArray, QIcon> m_heads;      // by look
    QByteArray m_listed;                   // what the list of characters shows
    QMenu m_menu;
    QMenu *m_styleMenu = nullptr;
    QActionGroup *m_styleGroup = nullptr;
    QSystemTrayIcon m_icon;
    QHash<QString, QAction *> m_styles, m_toys;
    QAction *m_power = nullptr, *m_yarn = nullptr, *m_sounds = nullptr, *m_hideTyping = nullptr, *m_login = nullptr;
};
