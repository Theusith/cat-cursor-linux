#include "Pose.h"

#include "Toys.h"

namespace cat {

std::optional<float> duration(Act a)
{
    switch (a) {
    case Act::leftPaw:
    case Act::rightPaw: return 0.42f;
    case Act::bothPaws: return 0.5f;
    case Act::fall: return 2.6f;
    case Act::purr: return 2.0f;
    case Act::stretch: return 1.3f;
    case Act::wake: return 0.9f;
    case Act::meow: return 1.1f;
    default: return std::nullopt;
    }
}

Pose Pose::rest()
{
    Pose p;
    p.hip = {-17, 0, 33}; p.chest = {11, 0, 34}; p.head = {23, 0, 58};
    p.fl = {13, 7, 5}; p.fr = {13, -7, 5}; p.hl = {-20, 7.5f, 5}; p.hr = {-20, -7.5f, 5}; p.tailBase = {-11, 0, 7};
    p.headPitch = 0.24f; p.tailUp = 0.98f; p.tailCurl = 0.135f; p.hipR = 14.5f; p.chestR = 13.5f; p.eyeOpen = 1; p.tailWave = 0.1f;
    return p;
}

namespace {

static_assert(sizeof(Pose) == 42 * sizeof(float), "the springs walk over Pose as an array of floats");

V3 all(float x) { return {x, x, x}; }

// How fast each joint follows its target, and how much it swings past (1 = not at all). Loose parts swing most.
Pose speedOf()
{
    Pose p;
    p.hip = all(1); p.chest = all(1); p.head = all(0.82f); p.fl = all(1.5f); p.fr = all(1.5f); p.hl = all(1.5f); p.hr = all(1.5f); p.tailBase = all(1);
    p.headYaw = 0.8f; p.headPitch = 0.8f; p.headRoll = 0.7f; p.earBack = 0.95f; p.tailUp = 0.55f; p.tailCurl = 0.42f; p.tailSide = 0.5f; p.tailSideCurl = 0.4f;
    p.rollX = 0.8f; p.rollY = 0.8f; p.lift = 1; p.hipR = 1; p.chestR = 1; p.eyeOpen = 2; p.mouth = 1.4f; p.tuck = 1.2f; p.squash = 0.9f; p.tailWave = 0.6f;
    return p;
}

Pose calmOf()
{
    Pose p;
    p.hip = all(0.68f); p.chest = all(0.68f); p.head = all(0.55f); p.fl = all(1); p.fr = all(1); p.hl = all(1); p.hr = all(1); p.tailBase = all(1);
    p.headYaw = 0.6f; p.headPitch = 0.5f; p.headRoll = 0.5f; p.earBack = 0.35f; p.tailUp = 0.75f; p.tailCurl = 0.7f; p.tailSide = 0.5f; p.tailSideCurl = 0.55f;
    p.rollX = 0.8f; p.rollY = 1; p.lift = 0.8f; p.hipR = 0.6f; p.chestR = 0.6f; p.eyeOpen = 1; p.mouth = 0.7f; p.tuck = 1; p.squash = 0.34f; p.tailWave = 1;
    return p;
}

// Moves `a` towards `goal` as if every joint hung on a spring.
void spring(Pose &a, Pose &v, Pose goal, float rate, float dt)
{
    static const Pose speed = speedOf(), calm = calmOf();
    const int steps = std::max(1, int(std::ceil(double(dt * 240))));
    const float h = dt / steps;
    float *x = reinterpret_cast<float *>(&a), *u = reinterpret_cast<float *>(&v);
    const float *g = reinterpret_cast<const float *>(&goal), *s = reinterpret_cast<const float *>(&speed), *c = reinterpret_cast<const float *>(&calm);
    for (int i = 0; i < int(sizeof(Pose) / sizeof(float)); i++) {
        const float w = rate * s[i];
        for (int n = 0; n < steps; n++) {
            u[i] = (u[i] + w * w * h * (g[i] - x[i])) / (1 + 2 * c[i] * w * h);
            x[i] += u[i] * h;
        }
    }
}

V3 foot(float p, float amp, float lift)
{
    p = frac(p);
    if (p < 0.55f)
        return {amp * (1 - 2 * p / 0.55f), 0, 0};
    const float q = (p - 0.55f) / 0.45f;
    return {amp * (-1 + 2 * smooth(q)), 0, lift * sin(PI * q)};
}

} // namespace

bool Animator::finished() const
{
    const auto d = duration(act);
    return d && t >= *d;
}

void Animator::play(Act a, bool restart)
{
    if (a == act && !restart)
        return;
    // A kick of squash and stretch sells the change of move.
    if ((act == Act::run && (a == Act::idle || a == Act::walk)) || act == Act::roll) m_motion.squash -= 2.6f;
    else if (a == Act::run) m_motion.squash -= 1.6f;
    else if (a == Act::sit || a == Act::sleep) m_motion.squash -= 1.4f;
    else if (a == Act::meow || a == Act::purr) m_motion.squash += 1.8f;
    else if (a == Act::bothPaws) m_motion.squash += 2.4f;
    else if (a == Act::stretch || a == Act::wake) m_motion.squash += 1;
    act = a;
    t = 0;
    if (a == Act::roll)
        rollAngle = 0;
    if (a == Act::play)
        toy = pickToy(toys);
}

void Animator::seek(float x)
{
    t = x;
    toyTime = x;
    toyShow = act == Act::play ? 1 : 0;
    time = x;
    phase = x * gait;
    rollAngle = x * rollSpeed;
    pose = target();
    m_motion = Pose();
}

void Animator::step(float dt)
{
    time += dt;
    // While the button is held, freeze the tap at the moment of contact.
    if (held && (act == Act::leftPaw || act == Act::rightPaw || act == Act::bothPaws) && t > 0.16f) t = 0.16f;
    else t += dt;
    if (const auto d = duration(act); d && t > *d)
        t = *d;
    if (act == Act::play)
        toyTime = t;
    toyShow += ((act == Act::play ? 1 : 0) - toyShow) * (1 - float(std::exp(double(-(act == Act::play ? 9 : 16) * dt))));
    phase = frac(phase + gait * dt);
    if (act == Act::roll)
        rollAngle += rollSpeed * dt;
    if (time > m_blinkAt + 0.16f) m_blinkAt = time + float(random(1.8, 4.5));
    if (time > m_twitchAt + 0.25f) m_twitchAt = time + float(random(2.5, 6));
    float rate = 19;
    switch (act) {
    case Act::leftPaw: case Act::rightPaw: case Act::bothPaws: rate = 46; break;
    case Act::walk: case Act::run: case Act::drag: case Act::roll: rate = 34; break;
    case Act::sleep: case Act::sit: case Act::loading: rate = 11; break;
    case Act::play: rate = 24; break;
    default: break;
    }
    // Whole-body rotations wrap, so unwind them before blending back.
    if (act != Act::roll && abs(pose.rollY) > PI) {
        pose.rollY = wrapAngle(pose.rollY);
        m_motion.rollY = 0;
    }
    const Pose goal = target();
    spring(pose, m_motion, goal, rate, min(dt, 0.05f));
    if (act == Act::roll) {
        pose.rollY = goal.rollY;
        m_motion.rollY = 0;
    }
    pose.squash = clamp(pose.squash, -0.22f, 0.2f);
    pose.eyeOpen = clamp01(pose.eyeOpen);
    pose.mouth = max(0.0f, pose.mouth);
    pose.tuck = clamp01(pose.tuck);
    pose.earBack = clamp(pose.earBack, -0.15f, 1);
    if (act != Act::roll) {
        pose.tailUp = max(-0.35f, pose.tailUp);
        pose.tailCurl = max(-0.12f, pose.tailCurl);
    }
}

EyeMode Animator::eyes() const
{
    switch (act) {
    case Act::sleep: return t > 0.8f ? EyeMode::closed : EyeMode::open;
    case Act::purr: case Act::meow: return EyeMode::happy;
    case Act::fall: return EyeMode::dizzy;
    case Act::play: return toyHappy(toy, t) ? EyeMode::happy : EyeMode::open;
    case Act::wake: return t < 0.55f ? EyeMode::closed : EyeMode::open;
    case Act::stretch: return t > 0.35f && t < 0.95f ? EyeMode::closed : EyeMode::open;
    default: return EyeMode::open;
    }
}

float Animator::spin() const
{
    return act == Act::purr ? smooth(t / 2) * 2 * PI : act == Act::fall ? smooth(t / 0.8f) * 4 * PI : 0;
}

Pose Animator::target() const
{
    Pose p = Pose::rest();
    const float breathe = sin(time * 2.4f);
    switch (act) {
    case Act::idle: case Act::purr: case Act::meow: case Act::leftPaw: case Act::rightPaw: case Act::bothPaws:
        p.head.z += breathe * 0.7f; p.chest.z += breathe * 0.4f;
        p.tailUp += sin(time * 1.7f) * 0.14f; p.tailCurl += sin(time * 1.7f - 0.9f) * 0.1f; p.tailSide = sin(time * 1.1f) * 0.3f;
        break;
    case Act::walk: walk(p); break;
    case Act::run: run(p); break;
    case Act::sit: sit(p); break;
    case Act::play: toyPose(toy, p, t); break;
    case Act::loading:
        sit(p);
        p.headRoll = sin(time * 2.6f) * 0.2f; p.head.y = -sin(time * 2.6f) * 2.5f;
        break;
    case Act::sleep:
        if (t < 0.45f) sit(p); else loaf(p);
        break;
    case Act::wake:
        if (t < 0.12f) loaf(p); else if (t < 0.65f) bow(p);
        break;
    case Act::stretch:
        if (t < 1.1f) { bow(p); p.tailUp += sin(time * 6) * 0.1f; }
        break;
    case Act::drag: {
        walk(p);
        const V3 hl = p.hl, hr = p.hr;
        bow(p);
        p.hl = hl; p.hr = hr;
        p.hip = {-13, 0, 35}; p.chest = {15, 0, 24}; p.head = {25, 0, 41};
        p.fl = {32, 5, 7}; p.fr = {32, -5, 7};
        break;
    }
    case Act::roll:
        p.hip = {-6, 0, 21}; p.chest = {6, 0, 23}; p.head = {9, 0, 27}; p.hipR = 18.5f; p.chestR = 18;
        p.fl = {12, 5, 11}; p.fr = {12, -5, 11}; p.hl = {3, 7, 7}; p.hr = {3, -7, 7};
        p.headPitch = -0.7f; p.earBack = 0.8f; p.tuck = 1; p.tailBase = {-13, 0, -4}; p.tailUp = -1.2f; p.tailCurl = 0.62f; p.tailWave = 0;
        p.rollY = rollAngle;
        break;
    case Act::fall:
        p.tailUp = 0.5f;
        if (t < 0.8f) {
            run(p); p.head.z += 4;
        } else if (t < 2.15f) {
            const float k = sin(time * 9) * 1.5f;
            p.rollX = PI * 0.9f; p.lift = 2;
            p.hip = {-16, 0, 33}; p.chest = {12, 0, 34}; p.head = {34, 0, 37}; p.headPitch = -0.85f; p.headYaw = 0.35f * viewSide();
            p.fl = {14 + k, 8, 1}; p.fr = {10 - k, -8, 1}; p.hl = {-20 - k, 8, 1}; p.hr = {-16 + k, -8, 1};
            p.tailUp = 0; p.tailCurl = 0.02f;
        } else {
            loaf(p); p.head.z += 8;
        }
        break;
    }

    switch (act) {
    case Act::leftPaw: case Act::rightPaw: case Act::bothPaws: {
        const bool both = act == Act::bothPaws;
        const float hit = 0.07f;
        if (t < hit) {          // lift the paw
            const V3 up{25, 0, 32};
            p.squash = 0.07f;
            if (both) {
                p.lift = 9; p.fl = up + V3{4, 6, -6}; p.fr = up + V3{4, -6, -6}; p.chest.z += 6; p.head += V3{0, 0, 5};
            } else {
                p.chest += V3{0, 0, 4}; p.head += V3{-2, 0, 4};
                if (act == Act::leftPaw) p.fl = up + V3{0, 7, 0}; else p.fr = up + V3{0, -7, 0};
            }
        } else if (t < 0.3f) {  // and slap it down on the pointer
            p.chest = {16, 0, 26}; p.head = {28, 0, 45}; p.headPitch = 0.05f;
            if (both || act == Act::leftPaw) p.fl = {32, 4, 5};
            if (both || act == Act::rightPaw) p.fr = {32, -4, 5};
            p.tailUp = 1.5f; p.squash = both ? -0.12f : -0.07f;
        }
        break;
    }
    case Act::meow: {
        const float k = smooth(t / 0.12f) * (1 - smooth((t - 0.8f) / 0.25f));
        p.squash = 0.07f * k; p.headPitch = 0.24f + 0.3f * k; p.head.z += 3 * k; p.mouth = k; p.earBack = 0.35f * k;
        break;
    }
    case Act::purr: {
        p.head.y = sin(time * 40) * 0.5f; p.hip.y = -sin(time * 40) * 0.5f; p.headPitch = 0.22f;
        const float f = phase * 1;
        p.fl += foot(f, 3, 4); p.hr += foot(f, 3, 4); p.fr += foot(f + 0.5f, 3, 4); p.hl += foot(f + 0.5f, 3, 4);
        break;
    }
    default: break;
    }

    // At rest, look towards the person at the screen, and keep the resting tail on the visible side.
    const float look = wrapAngle(-PI / 2 - heading);
    switch (act) {
    case Act::sit: case Act::loading: case Act::sleep:
        p.headYaw = max(-0.5f, min(0.5f, look)); p.tailSide *= viewSide(); p.tailSideCurl *= viewSide();
        break;
    case Act::idle: p.headYaw = max(-0.25f, min(0.25f, look)); break;
    default: break;
    }
    if (act == Act::idle || act == Act::walk || act == Act::run) {
        const float lean = push * 6, bend = max(-1.0f, min(1.0f, turnRate * 0.09f));
        p.chest.x -= lean * 0.4f; p.head.x -= lean; p.head.z -= abs(lean) * 0.3f; p.hip.z -= max(0.0f, -lean) * 0.6f; p.earBack += max(0.0f, push) * 0.5f;
        p.tailUp -= push * 0.12f; p.tailSide -= bend * 0.8f; p.tailSideCurl -= bend * 0.05f;
        p.headYaw += bend * 0.35f; p.headRoll -= bend * 0.16f; p.head.y += bend * 3; p.hip.y -= bend * 2;
    }
    if (act == Act::idle || act == Act::sit || act == Act::walk || act == Act::loading || act == Act::play) {
        if (time > m_blinkAt) p.eyeOpen = 0;
        if (time > m_twitchAt) p.earBack += 0.3f;
    }
    return p;
}

void Animator::walk(Pose &p) const
{
    const float a = 11, w = phase * 2 * PI;
    p.fl += foot(phase, a, 8); p.hr += foot(phase + 0.08f, a, 7); p.fr += foot(phase + 0.5f, a, 8); p.hl += foot(phase + 0.58f, a, 7);
    const float bob = sin(w * 2) * 1.6f;
    p.hip.z += bob; p.chest.z -= bob * 0.6f; p.head.z -= bob * 0.5f; p.head.x += sin(w * 2 + 0.6f) * 0.9f;
    p.hip.y = sin(w) * 1.2f; p.chest.y = -sin(w) * 1;
    p.tailUp = 0.95f + sin(w * 2) * 0.07f; p.tailSide = sin(w) * 0.32f; p.tailCurl = 0.15f; p.tailWave = 0.14f; p.squash = sin(w * 2 + 0.5f) * 0.022f; p.headRoll = sin(w) * 0.045f;
}

void Animator::run(Pose &p) const
{
    const float w = phase * 2 * PI, s = sin(w), c = cos(w);
    p.hip = {-18 - s * 4, 0, 29 + c * 4}; p.chest = {12 + s * 4, 0, 30 - c * 3}; p.head = {27 + s * 3, 0, 50 - c * 2.5f};
    p.lift = max(0.0f, s) * 7;
    p.fl = {14 + s * 20, 6, 5 + max(0.0f, c) * 9}; p.fr = {14 + sin(w - 0.5f) * 20, -6, 5 + max(0.0f, cos(w - 0.5f)) * 9};
    p.hl = {-17 - s * 19, 6.5f, 5 + max(0.0f, -c) * 7}; p.hr = {-17 - sin(w - 0.4f) * 19, -6.5f, 5 + max(0.0f, -cos(w - 0.4f)) * 7};
    p.squash = s * 0.05f; p.tailUp = 0.6f + c * 0.2f; p.tailCurl = 0.07f + s * 0.05f; p.tailWave = 0.16f; p.earBack = 0.35f; p.hipR = 13.5f; p.chestR = 12.5f;
}

void Animator::sit(Pose &p) const
{
    const float b = sin(time * 2.1f);
    p.hip = {-8, 0, 17}; p.chest = {4, 0, 38 + b * 0.5f}; p.head = {9, 0, 63 + b * 0.8f}; p.hipR = 18.5f + b * 0.2f; p.chestR = 14.5f;
    p.fl = {12, 5, 5}; p.fr = {12, -5, 5}; p.hl = {5, 11, 5}; p.hr = {5, -11, 5};
    p.tailBase = {-13, 0, -10}; p.tailUp = -0.1f; p.tailCurl = 0.07f + max(0.0f, sin(time * 1.3f)) * 0.09f;
    p.tailSide = 0.85f + sin(time * 0.9f) * 0.12f; p.tailSideCurl = 0.25f + sin(time * 0.9f - 0.8f) * 0.07f; p.tailWave = 0;
}

void Animator::loaf(Pose &p) const
{
    const float b = sin(time * 1.6f);
    p.hip = {-12, 0, 15 + b * 0.5f}; p.chest = {6, 0, 14}; p.head = {17, 3, 20 + b * 0.5f}; p.hipR = 16 + b * 0.5f; p.chestR = 14;
    p.fl = {14, 7, 5}; p.fr = {14, -7, 5}; p.hl = {-6, 11, 5}; p.hr = {-6, -11, 5};
    p.headPitch = 0.1f; p.headRoll = 0.13f; p.tailBase = {-13, 0, -9}; p.tailUp = 0; p.tailCurl = 0; p.tailSide = 1; p.tailSideCurl = 0.42f; p.tailWave = 0;
}

void Animator::bow(Pose &p)
{
    p.hip = {-14, 0, 37}; p.chest = {15, 0, 19}; p.head = {24, 0, 34}; p.headPitch = 0.2f;
    p.fl = {35, 6, 5}; p.fr = {35, -6, 5}; p.tailUp = 1.2f; p.tailCurl = 0.1f;
}

} // namespace cat
