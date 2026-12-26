#include "Cat.h"

#include <algorithm>
#include <cmath>

Cat::Cat(const cat::Style &style, double size) : m_style(style)
{
    m_follower.size = size;
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &Cat::tick);
    // Input is noticed before the pointer's new position arrives: give it time to say it was the mouse.
    m_typingCheck.setSingleShot(true);
    m_typingCheck.setInterval(100);
    connect(&m_typingCheck, &QTimer::timeout, this, &Cat::checkTyping);
}

void Cat::setSize(double size)
{
    if (size == m_follower.size)
        return;
    m_follower.size = size;
    hurry();
}

void Cat::setOpacity(float opacity)
{
    if (opacity == m_opacity)
        return;
    m_opacity = opacity;
    hurry();
}

void Cat::setNaps(bool on)
{
    m_follower.allowSleep = on;
}

void Cat::setToy(cat::Plaything toy)
{
    m_follower.toy = toy;
}

void Cat::setHideWhileTyping(bool on)
{
    m_hideTyping = on;
    if (!on) {
        m_typingCheck.stop();
        m_typing = false;
    }
}

void Cat::setUserActive(bool active)
{
    m_active = active;
    if (active && m_hideTyping && m_known && !m_away)
        m_typingCheck.start();
}

// Something was used and the mouse did nothing: it was typed. No key is ever read.
void Cat::checkTyping()
{
    // The follower calls a slow mouse still (under half a point a frame), so ask the pointer too.
    if (m_follower.idle > 0.35 && m_moved.elapsed() > 450) {
        m_typing = true;
        tick();
    }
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
    m_typingCheck.stop();       // a volume key: the cat has something to say about that
    m_typing = false;
    hurry();
}

void Cat::pointerMoved(QPointF global)
{
    if (global != m_pointer) {
        m_moved.restart();
        m_typing = false;       // back at the mouse
    }
    m_pointer = global;
    if (!m_known) {
        m_known = true;
        m_follower.jump({global.x() + 60, -global.y() + 30});
        m_clock.start();
        m_moved.start();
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
    m_moved.restart();      // letting go of a button is not typing
    m_typing = false;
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
    sample.typed = m_active;                        // no playing while somebody is here
    sample.p = {m_pointer.x(), -m_pointer.y()};     // the cat counts upwards
    m_input.leftClicks = m_input.rightClicks = m_input.otherClicks = 0;
    m_input.scroll = 0;
    m_input.volume.reset();
    const cat::P2 was = m_follower.pos;
    m_follower.step(dt, sample);
    if (m_follower.cue && !m_away && !m_typing)
        Q_EMIT acted(*m_follower.cue);
    // A click or the wheel, or long gone from the keyboard and playing: show up again.
    if (m_typing && (m_follower.idle < 0.05 || (m_follower.calm > 30 && m_follower.anim.act == cat::Act::play)))
        m_typing = false;
    const bool hidden = m_away || m_typing;
    m_fade += ((hidden ? 0 : 1) - m_fade) * float(1 - std::exp(-10 * dt));       // as windows/Overlay.cs
    if (hidden && m_fade < 0.01f) {
        m_fade = 0;
        if (m_away) {           // nothing to do until the program is closed or left
            m_gone = true;
            m_timer.stop();
        }
    }

    const cat::Animator &a = m_follower.anim;
    const double z = m_follower.size * m_follower.shrink;
    const QRectF canvas(m_follower.pos.x - cat::kOriginX * z, -m_follower.pos.y - (cat::kCanvasH - cat::kOriginY) * z,
                        cat::kCanvasW * z, cat::kCanvasH * z);
    const float spinner = a.act == cat::Act::loading ? cat::frac(a.time * 1.1f) : -1;
    Q_EMIT changed({cat::buildRig(a.pose, m_style, a.heading + a.spin(), a.eyes(), spinner, a.time),
                    {a.act, a.t, a.heading, a.loudness, a.toy, a.toyTime, a.toyShow}, m_style, canvas, m_fade * m_opacity});
    if (m_gone)
        return;

    // Napping costs next to nothing: drop the frame rate when little is happening.
    const bool fading = hidden ? m_fade > 0 : m_fade < 0.99f;
    m_quiet = !fading && m_follower.idle > 1.5 && a.act != cat::Act::play
        && cat::hypot(m_follower.pos.x - was.x, m_follower.pos.y - was.y) < 0.05;
    const bool asleep = a.act == cat::Act::sleep && m_follower.idle > 45;
    // While busy the screen sets the pace; the timer only covers frames the compositor never takes.
    m_timer.start(asleep ? 55 : m_quiet ? 26 : 50);
}
