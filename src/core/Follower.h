// Decides what the cat does and where it stands. Port of windows/Follower.cs.
#pragma once

#include "Pose.h"

#include <optional>
#include <utility>
#include <vector>

namespace cat {

struct P2 {
    double x = 0, y = 0;
};

// One frame of mouse state. y points up.
struct MouseSample {
    P2 p;
    bool left = false, right = false, other = false;            // currently held
    int leftClicks = 0, rightClicks = 0, otherClicks = 0;       // new presses since last frame
    double scroll = 0;
    std::optional<float> volume;                                // set when the volume just changed
    bool busy = false, small = false, typed = false;
};

class Follower
{
public:
    Animator anim;
    P2 pos{400, 400};               // the cat's feet
    double size = 1;                // points per rig unit
    bool allowSleep = true;
    Plaything toy = Plaything::none;    // what it plays with when nothing happens
    double calm = 0;                // no mouse and no keyboard
    double shrink = 1, idle = 0, gap = 0;
    std::optional<Act> cue;         // set for the one frame where a move with a sound begins

    void step(double dt, const MouseSample &m);
    void jump(P2 p);

private:
    std::optional<P2> m_last, m_trail, m_downAt;    // trail: dragged behind the pointer like a leash
    double m_playFrom = 12, m_playFor = 15;
    double m_velocity = 0, m_scrollIdle = 9, m_dirX = 0, m_runX = 0, m_runStart = 0, m_clock = 0, m_cooldown = 0, m_nextStretch = 14;
    float m_wanted = -2.3f;
    bool m_dragging = false;
    std::vector<std::pair<double, double>> m_reversals;     // when, and how fast
};

} // namespace cat
