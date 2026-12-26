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

void Cat::setStyle(const cat::Style &style)
{
    m_style = style;
    if (m_known && !m_gone)
        tick();
}

void Cat::setAway(bool away)
{
    if (away == m_away)
        return;
    m_away = away;
    if (!m_known)
        return;
    if (m_gone && !away) {
        m_gone = false;
        m_input.leftClicks = m_input.rightClicks = m_input.otherClicks = 0;     // meant for the other program
        m_input.scroll = 0;
        m_input.volume.reset();
        m_follower.jump({m_pointer.x() + 60, -m_pointer.y() + 30});
        m_clock.restart();
        tick();
    } else if (!m_gone) {
        tick();
    }
}

void Cat::volume(float level)
{
    m_input.volume = level;
    hurry();
}

void Cat::pointerMoved(QPointF global)
{
    m_pointer = global;
    if (!m_known) {
        m_known = true;
        m_follower.jump({global.x() + 60, -global.y() + 30});
        m_clock.start();
        tick();
    } else if (!m_gone && m_quiet && secondsSinceTick() > 0.004) {
        tick();         // wake up at once
    }
}

void Cat::pressed(int button)
{
    ++(button == 0 ? m_input.leftClicks : button == 1 ? m_input.rightClicks : m_input.otherClicks);
    hurry();
}

void Cat::held(bool left, bool right, bool middle)
{
    m_input.left = left;
    m_input.right = right;
    m_input.other = middle;
}

void Cat::scrolled(double notches)
{
    m_input.scroll += notches * 6;      // as in windows/Overlay.cs
    hurry();
}

// Something happened while frames were few: do not wait for the next one.
void Cat::hurry()
{
    if (m_known && !m_gone && m_quiet && secondsSinceTick() > 0.004)
        tick();
}

void Cat::frameShown()
{
    if (!m_known || m_quiet || m_gone)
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

    cat::MouseSample sample = m_input;
    sample.p = {m_pointer.x(), -m_pointer.y()};     // the cat counts upwards
    m_input.leftClicks = m_input.rightClicks = m_input.otherClicks = 0;
    m_input.scroll = 0;
    m_input.volume.reset();
    const cat::P2 was = m_follower.pos;
    m_follower.step(dt, sample);
    if (m_follower.cue && !m_away)
        Q_EMIT acted(*m_follower.cue);
    m_fade += ((m_away ? 0 : 1) - m_fade) * float(1 - std::exp(-10 * dt));       // as windows/Overlay.cs
    if (m_away && m_fade < 0.01f) {
        m_gone = true;
        m_fade = 0;
        m_timer.stop();
    }

    const cat::Animator &a = m_follower.anim;
    const double z = m_follower.size * m_follower.shrink;
    const QRectF canvas(m_follower.pos.x - cat::kOriginX * z, -m_follower.pos.y - (cat::kCanvasH - cat::kOriginY) * z,
                        cat::kCanvasW * z, cat::kCanvasH * z);
    const float spinner = a.act == cat::Act::loading ? cat::frac(a.time * 1.1f) : -1;
    Q_EMIT changed(cat::buildRig(a.pose, m_style, a.heading + a.spin(), a.eyes(), spinner, a.time), canvas, m_fade);
    if (m_gone)
        return;

    // Napping costs next to nothing: drop the frame rate when little is happening.
    const bool fading = m_away || m_fade < 0.99f;
    m_quiet = !fading && m_follower.idle > 1.5 && cat::hypot(m_follower.pos.x - was.x, m_follower.pos.y - was.y) < 0.05;
    const bool asleep = a.act == cat::Act::sleep && m_follower.idle > 45;
    // While busy the screen sets the pace; the timer only covers frames the compositor never takes.
    m_timer.start(asleep ? 55 : m_quiet ? 26 : 50);
}
