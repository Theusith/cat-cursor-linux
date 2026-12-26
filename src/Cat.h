#pragma once

#include "core/Follower.h"
#include "core/Rig.h"

#include <QElapsedTimer>
#include <QObject>
#include <QPointF>
#include <QRectF>
#include <QTimer>

// The cat on the screen: moves it along with time and the pointer, and says what to draw.
// Takes the place of the loop in windows/Overlay.cs.
class Cat : public QObject
{
    Q_OBJECT

public:
    Cat(const cat::Style &style, double size);

    void pointerMoved(QPointF global);      // logical pixels across all screens, y down
    void frameShown();                      // the screen took the last frame: ready for the next
    void pressed(int button);               // 0 left, 1 right, 2 middle
    void held(bool left, bool right, bool middle);
    void scrolled(double notches);          // up and right are positive

Q_SIGNALS:
    void changed(const cat::RigFrame &frame, const QRectF &canvas);

private:
    void tick();
    void hurry();
    qreal secondsSinceTick() const { return m_clock.nsecsElapsed() / 1e9; }

    cat::Follower m_follower;
    cat::Style m_style;
    cat::MouseSample m_input;       // buttons and wheel since the last frame
    QPointF m_pointer;
    QElapsedTimer m_clock;
    QTimer m_timer;
    bool m_known = false;
    bool m_quiet = false;       // little is happening: fewer frames
};
