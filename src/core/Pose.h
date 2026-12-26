// What the cat is doing, turned into joint positions. Port of windows/Pose.cs.
#pragma once

#include "Maths.h"

#include <optional>

namespace cat {

enum class Act { idle, walk, run, sit, loading, sleep, wake, leftPaw, rightPaw, bothPaws, drag, fall, purr, stretch, meow, roll, play };
enum class EyeMode { open = 0, happy = 1, closed = 2, dizzy = 3 };
enum class Plaything { none, any, yarn, mouse, feather, fish };

// Length of one play; empty = lasts as long as the situation does.
std::optional<float> duration(Act a);

// Joint positions in cat space: x forward, y left, z up. Plain floats only, so the springs can walk over the memory.
struct Pose {
    V3 hip, chest, head, fl, fr, hl, hr, tailBase;
    float headYaw = 0, headPitch = 0, headRoll = 0, earBack = 0, tailUp = 0, tailCurl = 0, tailSide = 0, tailSideCurl = 0,
          rollX = 0, rollY = 0, lift = 0, hipR = 0, chestR = 0, eyeOpen = 0, mouth = 0, tuck = 0, squash = 0, tailWave = 0;

    static Pose rest();
};

// Turns "what the cat is doing" into a pose, blending smoothly between moves.
class Animator
{
public:
    Act act = Act::idle;
    float t = 0, time = 0;
    Pose pose = Pose::rest();
    float turnRate = 0, push = 0;       // set by the follower: turning speed, and speeding up (+) or braking (-)
    float heading = -2.3f;              // ground angle; 0 = right, -pi/2 = towards the viewer
    float phase = 0;                    // walk cycle
    float gait = 1.3f;                  // cycles per second, set by the follower
    bool held = false;                  // button still down: keep the paw on the ground
    float rollAngle = 0, rollSpeed = 5, loudness = 0.7f;
    Plaything toys = Plaything::yarn, toy = Plaything::yarn;    // what it may play with, and the toy in use
    float toyTime = 0, toyShow = 0;     // it pops in, and shrinks away when play stops

    bool finished() const;
    void play(Act a, bool restart = false);
    void seek(float x);
    void step(float dt);

    EyeMode eyes() const;
    float spin() const;                 // extra turn on top of the heading

private:
    float viewSide() const { return cos(heading) <= 0 ? 1 : -1; }
    Pose target() const;
    void walk(Pose &p) const;
    void run(Pose &p) const;
    void sit(Pose &p) const;
    void loaf(Pose &p) const;
    static void bow(Pose &p);

    Pose m_motion;                      // how fast every joint is moving
    float m_blinkAt = 2, m_twitchAt = 3;
};

} // namespace cat
