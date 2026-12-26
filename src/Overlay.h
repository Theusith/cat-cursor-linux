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

    // `canvas` is where the cat's canvas goes, in logical pixels across all screens.
    void showCat(const cat::RigFrame &frame, const QRectF &canvas);

protected:
    void initializeGL() override;
    void paintGL() override;

private:
    std::unique_ptr<CatRenderer> m_renderer;
    cat::RigFrame m_frame;
    QRectF m_canvas;
};
