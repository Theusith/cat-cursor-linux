#include "Yarn.h"
#include "LayerScreen.h"

#include "core/Maths.h"

#include <LayerShellQt/Window>

#include <QGuiApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>

#include <algorithm>
#include <cmath>

namespace {

constexpr int kSide = 64;
constexpr double kRadius = 17;

double length(const QPointF &v)
{
    return std::hypot(v.x(), v.y());
}

} // namespace

Yarn::Yarn(const QPointF &pointer, const QList<QRect> &areas)
    : m_areas(areas), m_pointer(pointer), m_lastPointer(pointer), m_ball(pointer)
{
    QScreen *screen = QGuiApplication::screenAt(pointer.toPoint());
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    setScreen(screen);
    setFlags(Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);
    QSurfaceFormat see = format();
    see.setAlphaBufferSize(8);
    setFormat(see);

    using Layer = LayerShellQt::Window;
    Layer *layer = Layer::get(this);
    layer->setScope(QStringLiteral("catcursor-yarn"));
    layer->setLayer(Layer::LayerOverlay);
    layer->setAnchors(Layer::Anchors(Layer::AnchorTop | Layer::AnchorLeft));     // placed by its margins
    layer->setExclusiveZone(-1);        // margins count from the edge of the screen, panels or not
    layer->setKeyboardInteractivity(Layer::KeyboardInteractivityNone);
    putOnScreen(layer, screen);

    resize(kSide, kSide);
    setMask(QRegion(kSide / 2 - 18, kSide / 2 - 18, 36, 36, QRegion::Ellipse));     // where the mouse counts
    setCursor(Qt::OpenHandCursor);

    m_speed = {cat::random(380, 620) * (cat::random(0, 1) < 0.5 ? 1 : -1), cat::random(-300, 300)};
    place();
    show();

    m_clock.start();
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &Yarn::step);
    m_timer.start(8);
}

void Yarn::place()
{
    const QPoint corner = screen()->geometry().topLeft();
    LayerShellQt::Window::get(this)->setMargins(
        QMargins(qRound(m_ball.x() - kSide / 2.0) - corner.x(), qRound(m_ball.y() - kSide / 2.0) - corner.y(), 0, 0));
    update();       // the new margins take effect with the next picture
}

QRectF Yarn::area() const
{
    const QRect here = screen()->geometry();
    for (const QRect &area : m_areas) {
        if (here.contains(area.center()))
            return area;
    }
    return here;
}

void Yarn::step()
{
    const double dt = std::clamp(m_clock.nsecsElapsed() / 1e9, 0.001, 0.05);
    m_clock.restart();
    const QPointF pointerSpeed = (m_pointer - m_lastPointer) / dt;
    m_lastPointer = m_pointer;
    const QPointF was = m_ball;

    if (m_grabbed) {
        if (m_held) {
            m_speed += (pointerSpeed - m_speed) * 0.35;
            m_spin += (m_pointer.x() - m_ball.x()) / kRadius;
            m_ball = m_pointer;
        } else {
            m_grabbed = false;
            const double s = length(m_speed), top = 1600;
            if (s > top)
                m_speed *= top / s;
        }
    } else {
        const QPointF away = m_ball - m_pointer;
        const double d = length(away), fast = length(pointerSpeed);
        if (!m_held && d < kRadius + 4 && fast > 420) {
            const double n = std::max(d, 1.0), push = std::min(700.0, fast * 0.45);
            m_speed = away / n * push * 0.4 + pointerSpeed / fast * push;
        }
        m_ball += m_speed * dt;
        m_spin += m_speed.x() * dt / kRadius;
        m_speed *= std::exp(-1.5 * dt);
        if (length(m_speed) < 3)
            m_speed = {};
        const QRectF b = area();
        if (m_ball.x() < b.left() + kRadius) { m_ball.setX(b.left() + kRadius); m_speed.setX(std::abs(m_speed.x()) * 0.7); }
        if (m_ball.x() > b.right() - kRadius) { m_ball.setX(b.right() - kRadius); m_speed.setX(-std::abs(m_speed.x()) * 0.7); }
        if (m_ball.y() < b.top() + kRadius) { m_ball.setY(b.top() + kRadius); m_speed.setY(std::abs(m_speed.y()) * 0.7); }
        if (m_ball.y() > b.bottom() - kRadius) { m_ball.setY(b.bottom() - kRadius); m_speed.setY(-std::abs(m_speed.y()) * 0.7); }
    }

    const bool moved = m_ball != was;
    if (moved)
        place();
    // Fine steps while it rolls; enough to feel a passing pointer while it rests.
    const int interval = m_grabbed || moved ? 8 : 16;
    if (m_timer.interval() != interval)
        m_timer.setInterval(interval);
}

void Yarn::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::RightButton) {
        Q_EMIT putAway();
    } else if (event->button() == Qt::LeftButton) {
        m_held = m_grabbed = true;
        m_speed = {};
        setCursor(Qt::ClosedHandCursor);
    }
}

void Yarn::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_held = false;
        setCursor(Qt::OpenHandCursor);
    }
}

void Yarn::paintEvent(QPaintEvent *)
{
    QPainter g(this);
    g.setCompositionMode(QPainter::CompositionMode_Source);
    g.fillRect(QRect(0, 0, width(), height()), Qt::transparent);
    g.setCompositionMode(QPainter::CompositionMode_SourceOver);
    g.setRenderHint(QPainter::Antialiasing);
    g.translate(0, kSide);      // y up, as in the original
    g.scale(1, -1);

    const QColor red(0xC2, 0x3A, 0x54), shade(0x8E, 0x22, 0x39);
    constexpr qreal r = 16;
    const auto round = [](const QColor &c, qreal w) { return QPen(c, w, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin); };
    const auto oval = [](QRectF box) {
        QPainterPath p;
        p.addEllipse(box);
        return p;
    };

    g.fillPath(oval({20, 11, 34, 11}), QColor(0, 0, 0, 36));
    QPainterPath thread(QPointF(38, 18));      // the loose end
    thread.cubicTo(48, 8, 52, 22, 61, 15);
    g.strokePath(thread, round(Qt::white, 4.6));
    g.fillPath(oval({32 - r - 1.8, 32 - r - 1.8, 2 * r + 3.6, 2 * r + 3.6}), Qt::white);
    g.strokePath(thread, round(red, 2));
    g.fillPath(oval({32 - r, 32 - r, 2 * r, 2 * r}), red);

    g.setClipPath(oval({32 - r + 0.4, 32 - r + 0.4, 2 * r - 0.8, 2 * r - 0.8}));
    const std::pair<double, int> windings[] = {{0.5, 5}, {-1.0, 4}, {2.2, 4}};
    for (const auto &[turn, lines] : windings) {
        g.save();
        g.translate(32, 32);
        g.rotate((turn - m_spin) * 57.29578);
        for (int i = 0; i < lines; i++) {
            const qreal q = 3 + i * 3.2;
            QPainterPath wound(QPointF(-r, q - 5));
            wound.cubicTo(-r / 3, q + 3, r * 0.23, q + 3.7, r * 0.7, q - 3);
            g.strokePath(wound, round(shade, 1.1));
        }
        g.restore();
    }
}
