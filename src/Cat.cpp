#include "Cat.h"

#include <algorithm>
#include <cmath>

Cat::Cat(const cat::Style &style, double size) : m_style(style)
{
    m_follower.size = size;
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &Cat::tick);
}

void Cat::pointerMoved(QPointF global)
{
    m_pointer = global;
    if (!m_known) {
        m_known = true;
        m_follower.jump({global.x() + 60, -global.y() + 30});
        m_clock.start();
        tick();
    } else if (m_quiet && secondsSinceTick() > 0.004) {
        tick();         // wake up at once
    }
}

void Cat::frameShown()
{
    if (!m_known || m_quiet)
        return;
    // At most 250 a second, since with two screens both report a frame. A report that comes too
    // soon is put off, never dropped: dropping it would leave only the slow fallback timer.
    const double wait = 0.004 - secondsSinceTick();
    if (wait <= 0)
        tick();
    else
        m_timer.start(int(std::ceil(wait * 1000)));
}

void Cat::tick()
{
    const double dt = std::clamp(secondsSinceTick(), 0.001, 0.05);
    m_clock.restart();

    cat::MouseSample sample;
    sample.p = {m_pointer.x(), -m_pointer.y()};     // the cat counts upwards
    const cat::P2 was = m_follower.pos;
    m_follower.step(dt, sample);

    const cat::Animator &a = m_follower.anim;
    const double z = m_follower.size * m_follower.shrink;
    const QRectF canvas(m_follower.pos.x - cat::kOriginX * z, -m_follower.pos.y - (cat::kCanvasH - cat::kOriginY) * z,
                        cat::kCanvasW * z, cat::kCanvasH * z);
    const float spinner = a.act == cat::Act::loading ? cat::frac(a.time * 1.1f) : -1;
    Q_EMIT changed(cat::buildRig(a.pose, m_style, a.heading + a.spin(), a.eyes(), spinner, a.time), canvas);

    // Napping costs next to nothing: drop the frame rate when little is happening.
    m_quiet = m_follower.idle > 1.5 && cat::hypot(m_follower.pos.x - was.x, m_follower.pos.y - was.y) < 0.05;
    const bool asleep = a.act == cat::Act::sleep && m_follower.idle > 45;
    // While busy the screen sets the pace; the timer only covers frames the compositor never takes.
    m_timer.start(asleep ? 55 : m_quiet ? 26 : 50);
}
