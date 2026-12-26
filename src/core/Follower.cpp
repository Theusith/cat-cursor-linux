#include "Follower.h"

#include "Rig.h"

namespace cat {

void Follower::step(double dt, const MouseSample &m)
{
    m_clock += dt;
    m_cooldown -= dt;
    cue.reset();
    const P2 from = m_last.value_or(m.p);
    m_last = m.p;
    const double dx = m.p.x - from.x, moved = hypot(dx, m.p.y - from.y), wasIdle = idle;
    if (moved > 0.5 || m.leftClicks + m.rightClicks + m.otherClicks > 0 || m.scroll != 0) idle = 0;
    else idle += dt;
    if (idle < wasIdle)
        m_nextStretch = random(12, 17);
    if (idle == 0 || m.typed) {
        if (calm > 0) {
            m_playFrom = random(11, 14);
            m_playFor = random(14, 20);
        }
        calm = 0;
    } else {
        calm += dt;
    }
    shrink += ((m.small ? 0.62 : 1) - shrink) * (1 - std::exp(-12 * dt));
    const double k = size * shrink;
    const Act act = anim.act;

    // Shake: several quick left-right reversals. Speed tells petting from shaking.
    if (dx != 0) {
        if (dx * m_dirX < 0) {
            if (abs(m_runX) > 14 && m_clock - m_runStart < 0.6)
                m_reversals.emplace_back(m_clock, abs(m_runX) / max(0.01, m_clock - m_runStart));
            m_runX = 0;
            m_runStart = m_clock;
        }
        if (m_runX == 0)
            m_runStart = m_clock - dt;
        m_runX += dx;
        m_dirX = dx;
    }
    std::erase_if(m_reversals, [this](const auto &r) { return m_clock - r.first > 1.3; });
    std::optional<Act> shake;
    if (m_reversals.size() >= 5 && m_cooldown <= 0 && !m.left) {
        double sum = 0;
        for (const auto &r : m_reversals)
            sum += r.second;
        shake = sum / m_reversals.size() > 1100 ? Act::fall : Act::purr;
        m_reversals.clear();
        m_cooldown = 3;
    }

    // Where to look and stand: paws just behind the pointer.
    const double dist = hypot(m.p.x - pos.x, m.p.y - pos.y);
    const P2 tail = m_trail.value_or(m.p);
    const double px = m.p.x - tail.x, py = m.p.y - tail.y, leash = hypot(px, py), reachLeash = 12 * k;
    m_trail = tail;
    if (leash > reachLeash) {
        m_trail = P2{m.p.x - px / leash * reachLeash, m.p.y - py / leash * reachLeash};
        m_wanted = float(std::atan2(py / 0.62, px));
    }
    // Settle facing the viewer, so the body never hides what the pointer is on for long.
    else if (idle > 0.35 && !m.left && act != Act::fall && act != Act::purr) {
        m_wanted = cos(m_wanted) <= 0 ? -2.35f : -0.8f;
    }
    const bool locked = (act == Act::fall || act == Act::purr) && !anim.finished();
    if (!locked) {
        float turn = wrapAngle(m_wanted - anim.heading);
        // Turn around through the front, so the face stays in view.
        if (abs(turn) > 2.2f && sin(m_wanted) < 0.4f && sin(anim.heading + turn / 2) > 0.1f)
            turn -= turn > 0 ? 2 * PI : -2 * PI;
        const float maxTurn = float(dt) * 15, now = clamp(turn * float(1 - std::exp(-18 * dt)), -maxTurn, maxTurn);
        anim.heading = wrapAngle(anim.heading + now);
        anim.turnRate += (now / float(dt) - anim.turnRate) * float(1 - std::exp(-20 * dt));
    } else {
        anim.turnRate = 0;
    }
    const V2 g = projectGround(cos(anim.heading) * 33, sin(anim.heading) * 33);
    const double ex = m.p.x - g.x * k - pos.x, ey = m.p.y - (g.y * k - 1) - pos.y, err = hypot(ex, ey);
    double speed = 0;
    gap = dist;
    // Busy spinning or purring: stay put, but glide along if the pointer leaves.
    const double pullIn = locked ? max(0.0, 1 - 90 / max(err, 1.0)) : 1;
    if (pullIn > 0) {
        const double f = (1 - std::exp(-(m.left ? 22.0 : 11.0) * dt)) * pullIn;
        pos.x += ex * f;
        pos.y += ey * f;
        speed = err * f / dt;
    }
    const double unit = speed / k;          // rig units per second
    const double push = (unit - m_velocity) * (1 - std::exp(-9 * dt));
    m_velocity += push;
    anim.push = clamp(float(push / dt) / 2200, -1, 1);

    // Pick the move, most urgent first.
    anim.held = m.left || m.right || m.other;
    if (m.leftClicks > 0)
        m_downAt = m.p;
    if (!m.left) {
        m_downAt.reset();
        m_dragging = false;
    } else if (m_downAt && hypot(m.p.x - m_downAt->x, m.p.y - m_downAt->y) > 6) {
        m_dragging = true;
    }
    m_scrollIdle = m.scroll != 0 ? 0 : m_scrollIdle + dt;
    const bool moving = unit > 26 || err > 9 * k;
    const auto hit = [this](Act a) { anim.play(a, true); cue = a; };
    if (shake) {
        if (*shake == Act::fall) {
            anim.heading = cos(anim.heading) <= 0 ? -2.75f : -0.4f;
            m_wanted = anim.heading;
        }
        hit(*shake);
    }
    else if (m.leftClicks > 0) hit(Act::leftPaw);
    else if (m.rightClicks > 0) hit(Act::rightPaw);
    else if (m.otherClicks > 0) hit(Act::bothPaws);
    else if (m_dragging) anim.play(Act::drag);
    else if (m.volume) {
        anim.loudness = *m.volume;
        const bool again = act == Act::meow;
        hit(Act::meow);
        if (again)
            anim.step(0.13f);       // already talking: skip the pop-in
    }
    else if (duration(act) && !anim.finished() && !(moving && (act == Act::stretch || act == Act::wake) && dist > 70 * k)) { }
    else if (m_scrollIdle < 0.32 && (abs(m.scroll) > 0 || act == Act::roll)) {
        if (act != Act::roll)
            cue = Act::roll;
        anim.play(Act::roll);
    }
    else if (moving) {
        if (act == Act::sleep && anim.t > 3 && dist < 90 * k) anim.play(Act::wake);
        else anim.play(unit > (act == Act::run ? 190 : 260) ? Act::run : Act::walk);
    }
    else if (m.busy) anim.play(Act::loading);
    else if (act == Act::sleep && idle < 0.1) anim.play(Act::wake);
    else if (idle > (toy == Plaything::none ? 40 : 80) && allowSleep) anim.play(Act::sleep);
    else if (toy != Plaything::none && calm > m_playFrom) {
        anim.toys = toy;
        if (calm < m_playFrom + m_playFor) {
            anim.play(Act::play);
        } else {
            m_playFrom = calm + random(8, 14);
            m_playFor = random(14, 20);
            anim.play(Act::sit);
        }
    }
    else if (idle > 6) {
        if (idle > m_nextStretch) {
            m_nextStretch = idle + random(14, 24);
            anim.play(Act::stretch, true);
        } else {
            anim.play(Act::sit);
        }
    }
    else anim.play(Act::idle);

    anim.gait = anim.act == Act::run ? float(min(3.4, max(2.0, unit / 120))) : float(min(2.6, max(1.1, unit / 55)));
    if (m.scroll != 0)
        anim.rollSpeed = clamp(float(abs(m.scroll)) * 1.1f + 4, 4, 16) * (m.scroll > 0 ? -1 : 1);
    anim.step(float(dt));
}

void Follower::jump(P2 p)
{
    pos = p;
    m_last = p;
    m_trail.reset();
}

} // namespace cat
