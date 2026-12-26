#include "Overlay.h"
#include "LayerScreen.h"

#include <LayerShellQt/Window>

#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLVersionFunctionsFactory>
#include <QScreen>

#include <cmath>
#include <cstdio>
#include <cstdlib>

Overlay::Overlay(QScreen *screen)
{
    setScreen(screen);
    // TransparentForInput gives the surface an empty input region: clicks reach what is underneath.
    setFlags(Qt::FramelessWindowHint | Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus);

    // Must be set up before the window is shown.
    using Layer = LayerShellQt::Window;
    Layer *layer = Layer::get(this);
    layer->setScope(QStringLiteral("catcursor"));
    layer->setLayer(Layer::LayerOverlay);
    layer->setAnchors(Layer::Anchors(Layer::AnchorTop | Layer::AnchorBottom | Layer::AnchorLeft | Layer::AnchorRight));
    layer->setExclusiveZone(-1);        // cover the panels too
    layer->setKeyboardInteractivity(Layer::KeyboardInteractivityNone);
    putOnScreen(layer, screen);

    resize(screen->size());
    show();
}

Overlay::~Overlay()
{
    makeCurrent();
    m_renderer.reset();
    doneCurrent();
}

void Overlay::initializeGL()
{
    m_renderer = std::make_unique<CatRenderer>();
    QString error;
    if (!m_renderer->init(&error)) {
        std::fprintf(stderr, "A placa de vídeo recusou o desenho do gato:\n%s\n", qPrintable(error));
        std::exit(1);
    }
}

void Overlay::showCat(const Scene &scene)
{
    if (scene.opacity <= 0) {
        // Nothing then stands between a game and the screen.
        if (isVisible())
            hide();
        m_scene.canvas = {};
        return;
    }
    if (!isVisible())
        show();
    const QRectF here = screen()->geometry();
    const bool was = here.intersects(m_scene.canvas), is = here.intersects(scene.canvas);
    m_scene = scene;
    if (was || is)
        update();       // at most once per screen refresh, with the newest frame
}

void Overlay::paintGL()
{
    // With desktop OpenGL, NVIDIA on Wayland leaves the window's draw buffer at GL_NONE, and then
    // everything is thrown away without any error. So it has to be asked for.
    if (auto *desktop = QOpenGLVersionFunctionsFactory::get<QOpenGLFunctions_3_3_Core>(context()))
        desktop->glDrawBuffer(GL_BACK);

    QOpenGLFunctions *gl = context()->functions();
    gl->glClearColor(0, 0, 0, 0);
    gl->glClear(GL_COLOR_BUFFER_BIT);
    const QRectF here = screen()->geometry();
    if (!here.intersects(m_scene.canvas))
        return;

    const qreal dpr = devicePixelRatio();
    const QSize target = size() * dpr;
    const QRectF local = m_scene.canvas.translated(-here.topLeft());
    // OpenGL counts from the bottom.
    const QPointF origin(local.left() * dpr, target.height() - local.bottom() * dpr);
    const float scale = float(local.width() * dpr / cat::kCanvasW);
    m_renderer->draw(m_scene.frame, target, origin, scale, m_scene.opacity);
    if (!effects::active(m_scene.moment))
        return;
    // The extras go on a picture of their own, pixel for pixel over the canvas.
    const QPoint corner(int(std::floor(origin.x())), int(std::floor(origin.y())));
    const QSize area(int(std::ceil(cat::kCanvasW * scale)) + 1, int(std::ceil(cat::kCanvasH * scale)) + 1);
    m_renderer->over(effects::picture(m_scene.moment, m_scene.frame, m_scene.style, area, origin - corner, scale, m_scene.opacity),
                     target, corner);
}
