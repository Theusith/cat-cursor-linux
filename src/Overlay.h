#pragma once

#include "CatRenderer.h"
#include "Scene.h"

#include <QOpenGLWindow>

#include <memory>

class QScreen;

// A see-through sheet over one screen: always on top, and the mouse goes straight through it.
class Overlay : public QOpenGLWindow
{
    Q_OBJECT

public:
    explicit Overlay(QScreen *screen);
    ~Overlay() override;

    // With no opacity left the window is taken off the screen altogether.
    void showCat(const Scene &scene);

protected:
    void initializeGL() override;
    void paintGL() override;

private:
    std::unique_ptr<CatRenderer> m_renderer;
    Scene m_scene;
};
