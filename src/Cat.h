#pragma once

#include "Scene.h"
#include "core/Follower.h"

#include <QElapsedTimer>
#include <QObject>
#include <QPointF>
#include <QTimer>

// The cat on the screen: moves it along with time and the pointer, and says what to draw.
// Takes the place of the loop in windows/Overlay.cs.
class Cat : public QObject
{
    Q_OBJECT

public:
    Cat(const cat::Style &style, double size);

    void setStyle(const cat::Style &style);
    void setAway(bool away);                // a full-screen program: fade out and keep still
    void setSize(double size);              // points per rig unit
    void setOpacity(float opacity);
    void setNaps(bool on);                  // whether it sleeps when left alone
    void setToy(cat::Plaything toy);        // what it plays with when left alone
    void setHideWhileTyping(bool on);
    void setUserActive(bool active);        // mouse or keyboard used in the last moment, or not

    void pointerMoved(QPointF global);      // logical pixels across all screens, y down
    void frameShown();                      // the screen took the last frame: ready for the next
    void pressed(int button);               // 0 left, 1 right, 2 middle
    void held(bool left, bool right, bool middle);
    void scrolled(double notches);          // up and right are positive
    void volume(float level);               // the system volume has just changed

Q_SIGNALS:
    void changed(const Scene &scene);
    void acted(cat::Act act);               // a move with a sound began

private:
    void tick();
    void hurry();
    void checkTyping();
    qreal secondsSinceTick() const { return m_clock.nsecsElapsed() / 1e9; }

    cat::Follower m_follower;
    cat::Style m_style;
    cat::MouseSample m_input;       // buttons and wheel since the last frame
    QPointF m_pointer;
    QElapsedTimer m_clock;
    QElapsedTimer m_moved;      // since the pointer last changed at all
    QTimer m_timer;
    QTimer m_typingCheck;
    bool m_known = false;
    bool m_quiet = false;       // little is happening: fewer frames
    bool m_away = false;
    bool m_active = false;      // somebody is at the mouse or the keyboard
    bool m_hideTyping = false;
    bool m_typing = false;      // hidden until the mouse moves again
    bool m_gone = false;        // faded out completely: nothing to do until it may come back
    float m_fade = 1;
    float m_opacity = 1;
};
