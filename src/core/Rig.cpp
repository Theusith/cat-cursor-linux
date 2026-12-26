#include "Rig.h"

namespace cat {

namespace {

static_assert(sizeof(Prim) == 80 && sizeof(Uniforms) == 256, "must match the std140 blocks in cat.frag");

constexpr float camS = 0.42f, camC = 0.9075f;       // the camera looks down about 25 degrees
const V3 kUp{0, 0, 1};

enum class Part { body = 0, neck, head, foreleg, forelow, hindleg, hindlow, paw, ear, tail, acc, white, muzzle };

class Rig
{
public:
    Rig(const Pose &p, float heading)
        : pose(p), ch(cos(heading)), sh(sin(heading)), cx(cos(p.rollX)), sx(sin(p.rollX)), cy(cos(p.rollY)), sy(sin(p.rollY)),
          rolling(abs(p.rollX) > 0.01f || abs(p.rollY) > 0.01f)
    {
        o.prims.reserve(80);
    }

    RigFrame build(const Style &s, EyeMode eyes, float spinner, float time, float shadow);

private:
    V3 rot(V3 v) const
    {
        if (!rolling)
            return v;
        const V3 a{v.x * cy + v.z * sy, v.y, -v.x * sy + v.z * cy};
        return {a.x, a.y * cx - a.z * sx, a.y * sx + a.z * cx};
    }
    V3 world(V3 q) const
    {
        constexpr float pivot = 23;
        q.z -= pivot; q = rot(q); q.z += pivot;
        q.x *= 1 - pose.squash * 0.5f; q.y *= 1 - pose.squash * 0.5f; q.z = q.z * (1 + pose.squash) + pose.lift;
        return {q.x * ch - q.y * sh, q.x * sh + q.y * ch, q.z};
    }
    V3 viewDir(V3 d) const
    {
        const V3 q = rot(d);
        const V3 w{q.x * ch - q.y * sh, q.x * sh + q.y * ch, q.z};
        return {w.x, w.y * camS + w.z * camC, -w.y * camC + w.z * camS};
    }
    static V3 proj(V3 w) { return {w.x + kOriginX, w.y * camS + w.z * camC + kOriginY, -w.y * camC + w.z * camS}; }
    static V2 ground(V3 w) { return {w.x + w.z * 0.24f + kOriginX, (w.y - w.z * 0.02f) * camS + kOriginY - 1}; }
    V2 flat(V3 p) const { const V3 q = proj(world(p)); return {q.x, q.y}; }
    V3 h(float f, float l, float u) const { return pose.head + (F * f + L * l + U * u) * hs; }

    void add(V3 a, float ra, V3 b, float rb, Part part, float k, V3 up = kUp, float t0 = 0, float t1 = 1, float side = 0)
    {
        const V3 wa = world(a), wb = world(b);
        const V2 ga = ground(wa), gb = ground(wb);
        o.prims.push_back({V4(proj(wa), ra), V4(proj(wb), rb), V4(ga.x, ga.y, gb.x, gb.y), V4(viewDir(up), k), V4(float(part), t0, t1, side)});
    }
    void leg(V3 root, V3 paw, bool front)
    {
        const V3 knee = V3::mix(root, paw, 0.52f) + V3{front ? -2.0f : 4.0f, 0, 0}, foot = paw + V3{3.2f, 0, 0};
        add(root, front ? 8.0f : 9.4f, knee, 6.7f, front ? Part::foreleg : Part::hindleg, 6, kUp, 0, 0.5f);
        add(knee, 6.7f, paw, 6, front ? Part::forelow : Part::hindlow, 4, kUp, 0.5f);
        add(paw, 6.2f, foot, 6, Part::paw, 2);
    }

    RigFrame o;
    const Pose pose;
    const float ch, sh, cx, sx, cy, sy;
    const bool rolling;
    V3 F, L, U;
    float hs = 1;
};

RigFrame Rig::build(const Style &s, EyeMode eyes, float spinner, float time, float shadow)
{
    // Torso
    const V3 axis = (pose.chest - pose.hip).unit();
    const V3 dorsal = (V3{-axis.z, 0, axis.x} + V3{0, 0, 0.001f}).unit();
    const float hr = pose.hipR * s.chub, cr = pose.chestR * s.chub;
    add(pose.hip, hr, pose.chest, cr, Part::body, 0, dorsal);

    // Head frame
    const float cyaw = cos(pose.headYaw), syaw = sin(pose.headYaw), cp = cos(pose.headPitch), sp = sin(pose.headPitch),
                cr2 = cos(pose.headRoll), sr = sin(pose.headRoll);
    F = {cyaw * cp, syaw * cp, sp};
    const V3 L0{-syaw, cyaw, 0}, U0 = V3::cross(F, L0);
    L = L0 * cr2 + U0 * sr;
    U = U0 * cr2 - L0 * sr;
    hs = s.head * 1.1f;
    const V3 neckEnd = V3::mix(pose.chest, pose.head, 0.6f);
    add(pose.chest, cr * 0.92f, neckEnd, 13 * hs, Part::neck, 9, dorsal);
    const float R = 19 * hs;
    add(h(-1.5f, 0, 2), 18 * hs, h(3, 0, -3), 16 * hs, Part::head, 8, U);
    const bool fox = s.animal == Animal::fox;
    if (fox || s.animal == Animal::dog)
        add(h(8, 0, -6), 10 * hs, h(fox ? 23.0f : 19.0f, 0, -7), (fox ? 3.2f : 7.0f) * hs, Part::muzzle, 5, U);
    if (s.animal == Animal::bear)
        add(h(8, 0, -6), 9 * hs, h(15, 0, -6), 7 * hs, Part::muzzle, 3, U);

    // Ears
    const float e = s.ears, back = pose.earBack;
    for (const float side : {1.0f, -1.0f}) {
        if (s.animal == Animal::bunny) {
            const float flop = 0.12f + back * 0.7f;
            const V3 mid = h(-3 - 18 * flop, side * 9, 12 + 22 * e), tip = h(-4 - 46 * flop, side * (11 + 6 * flop), 10 + 46 * e * (1 - flop * 0.5f));
            add(h(-1, side * 7, 11), 6, mid, 7.2f, Part::ear, 5, F, 0, 0.5f, side);
            add(mid, 7.2f, tip, 3.6f, Part::ear, 3, F, 0.5f, 1, side);
        } else if (s.animal == Animal::bear) {
            add(h(-2, side * 12, 12), 7 * e, h(-3 - 4 * back, side * 14, 17), 7 * e, Part::ear, 2, F, 0, 1, side);
        } else if (s.animal == Animal::dog) {
            add(h(-2, side * 13, 12), 6, h(-3 - 6 * back, side * 20, 6), 7.5f * e, Part::ear, 3, F, 0, 0.5f, side);
            add(h(-3 - 6 * back, side * 20, 6), 7.5f * e, h(-2 - 12 * back, side * 21, 6 - 15 * e), 6 * e, Part::ear, 2, F, 0.5f, 1, side);
        } else {    // Two bones, wide in the middle, for a leaf shape instead of a spike.
            const float tall = (24 - 6 * back) * e * (1 - pose.tuck * 0.55f);
            const V3 mid = h(-2.5f - 4 * back, side * (11 + 2 * back), 9 + tall * 0.5f), tip = h(-4 - 11 * back, side * (13 + 6 * back), 9 + tall);
            add(h(-2, side * 9, 7), 10.5f, mid, 6.9f, Part::ear, 6, F, 0, 0.5f, side);
            add(mid, 6.9f, tip, 1.5f + pose.tuck * 3, Part::ear, 5, F, 0.5f, 1, side);
        }
    }

    leg(pose.chest + V3{0, 6, -3}, pose.fl, true);
    leg(pose.chest + V3{0, -6, -3}, pose.fr, true);
    leg(pose.hip + V3{-1, 7, -3}, pose.hl, false);
    leg(pose.hip + V3{-1, -7, -3}, pose.hr, false);

    // Tail
    V3 tp = pose.hip + pose.tailBase;
    float el = pose.tailUp, sd = pose.tailSide;
    if (s.animal == Animal::bunny || s.animal == Animal::bear) {
        const V3 n = pose.hip + V3{-hr * 0.95f, 0, 4};
        add(n, 7 * s.tail, n + V3{-1, 0, 1}, 7 * s.tail, s.animal == Animal::bunny ? Part::white : Part::tail, 1);
    } else {
        constexpr int n = 18;
        const float seg = 60 * s.tail * (1 - pose.tuck * 0.55f) / n;
        const auto rad = [&s](float t) {
            return 5.2f - 2.2f * t + (s.fluff - 1) * 4.2f * sin(PI * min(1.0f, 0.12f + t * 0.86f)) + (t == 0 ? 0.8f : 0.0f);
        };
        for (int i = 0; i < n; i++) {
            V3 q = tp + V3{-cos(el) * cos(sd), cos(el) * sin(sd), sin(el)} * seg;
            if (!rolling)
                q.z = max(q.z, 4.5f);
            const float t0 = float(i) / n, t1 = float(i + 1) / n;
            add(tp, rad(t0), q, rad(t1), Part::tail, i == 0 ? 7.0f : 1.5f, V3{-1, 0, 0}, t0, t1);
            tp = q;
            // Curls more towards the tip, with a slow wave running down it.
            const float w = float(i) / (n - 1), share = 7.0f / n * (0.55f + 0.9f * w);
            el += pose.tailCurl * 1.16f * share;
            sd += (pose.tailSideCurl + pose.tailWave * sin(time * 3.2f - w * 3.4f)) * share;
        }
    }

    // Accessories
    if (s.accessory == Accessory::collar || s.accessory == Accessory::bow) {
        const V3 n = V3::mix(pose.chest, pose.head, 0.42f), f = (pose.head - pose.chest).unit(),
                 fw = (V3{f.z, 0, -f.x} + V3{0.001f, 0, 0}).unit();
        const float r = 12.6f * max(s.chub, hs);
        V3 prev = n + fw * (r * 0.9f);
        for (int i = 1; i <= 10; i++) {
            const float a = i / 10.0f * 2 * PI;
            const V3 q = n + (fw * (cos(a) * 0.9f) + V3{0, 1, 0} * sin(a)) * r;
            add(prev, 2.6f, q, 2.6f, Part::acc, 0);
            prev = q;
        }
        const V3 c = n + fw * (r + 2.5f) - f;
        if (s.accessory == Accessory::collar) {
            add(c - f * 2.5f, 4, c - f * 3, 4, Part::white, 0);
        } else {
            for (const float y : {1.0f, -1.0f})
                add(c + V3{0, y, 0}, 1.6f, c + V3{0, y * 8.5f, 0} + f * 0.5f, 5, Part::acc, 0);
            add(c + fw * 2, 2.6f, c + fw * 2, 2.5f, Part::white, 0);
        }
    } else if (s.accessory == Accessory::santa) {
        const float tilt = sin(time * 2) * 2;
        V3 prev = h(1, 12.5f, 14.5f);
        for (int i = 1; i <= 10; i++) {
            const float a = i / 10.0f * 2 * PI;
            const V3 q = h(1 + 10 * -sin(a), 12.5f * cos(a), 14.5f);
            add(prev, 3.6f, q, 3.6f, Part::white, 0);
            prev = q;
        }
        add(h(0, 0, 17), 11.5f, h(-5, 4, 33), 5.5f, Part::acc, 0);
        add(h(-5, 4, 33), 5.5f, h(-12, 14 + tilt, 34), 2.6f, Part::acc, 1);
        add(h(-13, 18 + tilt, 30), 4.8f, h(-13, 18 + tilt, 30.1f), 4.8f, Part::white, 0);
    }

    // Face frame, colours and switches for the shader
    const V3 hc = proj(world(h(1.2f, 0, 0)));
    const V4 fur = colour(s.fur);
    const float lum = fur.x * 0.3f + fur.y * 0.59f + fur.z * 0.11f;
    const auto line = [lum](float x) { return lum < 0.25f ? x + (1 - x) * 0.26f : x * 0.72f; };
    o.u.headC = V4(hc, R);
    o.u.headF = V4(viewDir(F), 0); o.u.headL = V4(viewDir(L), 0); o.u.headU = V4(viewDir(U), 0);
    o.u.fur = fur; o.u.fur2 = colour(s.fur2); o.u.eye = colour(s.eye); o.u.pupil = colour(s.pupil);
    o.u.outline = colour(s.outline); o.u.inner = colour(s.inner); o.u.acc = colour(s.accessoryColor);
    o.u.line = V4(line(fur.x), line(fur.y), line(fur.z), 1);
    o.u.p1 = V4(float(s.pattern), 3.4f * s.outlineWidth, float(eyes), pose.eyeOpen);
    o.u.p2 = V4(pose.mouth, spinner, s.nose ? 1.0f : 0.0f, s.eyeSize);
    o.u.p3 = V4(0.17f * shadow, s.pupilSize, float(s.animal), 0);
    o.u.view = V4(0, 0, float(o.prims.size()), time);
    o.head = {hc.x, hc.y};
    o.earTop = {hc.x, max(flat(h(-4, 13, 38)).y, flat(h(-4, -13, 38)).y)};
    o.paw = flat(V3::mix(pose.fl, pose.fr, clamp01((pose.fr.x - pose.fl.x) / 12 + 0.5f)) + V3{5, 0, -4});
    return std::move(o);
}

} // namespace

V2 projectGround(float x, float y) { return {x, y * camS}; }

RigFrame buildRig(const Pose &pose, const Style &style, float heading, EyeMode eyes, float spinner, float time, float shadow)
{
    return Rig(pose, heading).build(style, eyes, spinner, time, shadow);
}

} // namespace cat
