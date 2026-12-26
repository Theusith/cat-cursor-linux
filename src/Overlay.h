#pragma once

#include "CatRenderer.h"

#include <QOpenGLWindow>
#include <QRectF>

#include <memory>

class QScreen;

// A see-through sheet over one screen: always on top, and the mouse goes straight through it.
class Overlay : public QOpenGLWindow
{
    Q_OBJECT

public:
    explicit Overlay(QScreen *screen);
    ~Overlay() override;

    // `canvas` is where the cat's canvas goes, in logical pixels across all screens. With no
    // opacity left the window is taken off the screen altogether.
    void showCat(const cat::RigFrame &frame, const QRectF &canvas, float opacity);

protected:
    void initializeGL() override;
    void paintGL() override;

private:
    std::unique_ptr<CatRenderer> m_renderer;
    cat::RigFrame m_frame;
    QRectF m_canvas;
    float m_opacity = 1;
};
