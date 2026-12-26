#pragma once

#include <QElapsedTimer>
#include <QList>
#include <QPointF>
#include <QRasterWindow>
#include <QRect>
#include <QTimer>

// A ball of yarn that lives on the screen. Drag it, throw it, or let the cat bump into it; a right
// click puts it away. Port of the Yarn in windows/Overlay.cs.
//
// It is a small window of its own, and only the ball takes the mouse: everything around it still
// goes to the windows underneath. Positions are logical pixels across all screens, y down.
class Yarn : public QRasterWindow
{
    Q_OBJECT

public:
    // Thrown from `pointer`. `areas` are the parts of the screens without panels.
    Yarn(const QPointF &pointer, const QList<QRect> &areas);

    void pointerMoved(const QPointF &pointer) { m_pointer = pointer; }
    void setAreas(const QList<QRect> &areas) { m_areas = areas; }

Q_SIGNALS:
    void putAway();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void step();
    void place();
    QRectF area() const;        // what the ball bounces inside

    QList<QRect> m_areas;
    QPointF m_pointer, m_lastPointer, m_ball, m_speed;
    double m_spin = 0;
    bool m_held = false;        // the left button, on the ball
    bool m_grabbed = false;
    QElapsedTimer m_clock;
    QTimer m_timer;
};
