#include "Toys.h"

namespace cat {

namespace {

// One tap of the ball: from which side, how far along, and whether it flies up this time.
void bat(float t, float &side, float &q, bool &high)
{
    const float c = t / 0.75f;
    const int n = int(c);
    side = n % 2 == 0 ? 1 : -1;
    q = frac(c);
    high = n % 5 == 4;
}

void crouch(Pose &p)
{
    p.hip = {-11, 0, 18}; p.chest = {6, 0, 30}; p.head = {17, 0, 50}; p.hipR = 18; p.chestR = 14; p.headPitch = -0.22f;
    p.fl = {19, 7, 5}; p.fr = {19, -7, 5}; p.hl = {-1, 11, 5}; p.hr = {-1, -11, 5};
}

} // namespace

Spot toyAt(Plaything toy, float t)
{
    Spot s;
    switch (toy) {
    case Plaything::mouse: {
        const float u = std::fmod(t, 5.6f), g = 2 * PI * smooth(u / 2.8f);
        s.p = {48 + 7 * sin(2 * g), 22 * sin(g), 5};
        s.back = u < 2.8f && cos(g) < 0;
        if (u > 3.1f && u < 4.6f) {
            s.p.y = sin(t * 42) * 0.7f;
            s.turn = sin(t * 31) * 0.05f;
        }
        break;
    }
    case Plaything::feather:
        s.p = {37 + 3 * sin(t * 2.3f), 15 * sin(t * 1.9f), 47 + 9 * sin(t * 3.1f)};
        s.turn = 0.45f * sin(t * 1.9f + 1.2f) + 0.12f * sin(t * 9);
        break;
    case Plaything::fish: {
        const float u = std::fmod(t, 6.4f);
        const V3 floor{42, 0, 6}, held{-1, 0, 53};
        if (u < 2.1f) {
            const float q = frac(u / 0.7f), hop = 4 * q * (1 - q);
            s.p = floor + V3{0, 0, 13 * hop};
            s.turn = sin(q * 2 * PI) * 0.5f;
        } else if (u < 5.4f) {
            const float k = smooth((u - 2.1f) / 0.4f);
            s.p = V3::mix(floor, held, k) + V3{0, sin(t * 15) * 0.8f * k, sin(t * 15) * 1.2f * k + 10 * sin(k * PI)};
            s.turn = k * (0.25f + sin(t * 15) * 0.09f);
        } else {
            const float k = smooth((u - 5.4f) / 0.5f);
            s.p = V3::mix(held, floor, k) + V3{0, 0, 10 * sin(k * PI)};
            s.turn = (1 - k) * 0.25f;
        }
        break;
    }
    default: {
        float a, q;
        bool high;
        bat(t, a, q, high);
        const float e = 1 - (1 - q) * (1 - q);
        s.p = {42, a * 12 * (1 - 2 * e), 8.5f + (high ? 34 : 4) * 4 * q * (1 - q)};
        s.turn = -s.p.y / 8.5f;
        break;
    }
    }
    return s;
}

void toyPose(Plaything toy, Pose &p, float t)
{
    const Spot at = toyAt(toy, t);
    const float y = at.p.y, z = at.p.z;
    p.tailBase = {-13, 0, -4}; p.tailUp = 0.35f; p.tailCurl = 0.1f; p.tailSide = sin(t * 5) * 0.6f; p.tailSideCurl = sin(t * 5 - 0.9f) * 0.12f;
    switch (toy) {
    case Plaything::mouse: {
        const float u = std::fmod(t, 5.6f);
        p.tailBase = {-11, 0, 5}; p.tailUp = 1;
        if (u < 2.8f) {             // low in front, back end wiggling
            const float w = u > 1.7f ? 1 : 0.3f;
            p.hip = {-15, sin(t * 17) * 2.6f * w, 33}; p.chest = {9, 0, 20}; p.head = {20, y * 0.22f, 35}; p.headPitch = -0.12f; p.headYaw = y * 0.034f;
            p.fl = {25, 6, 5}; p.fr = {25, -6, 5}; p.tailSide = sin(t * 9) * 0.5f;
        } else if (u < 3.1f) {      // jump
            p.lift = 15 * sin((u - 2.8f) / 0.3f * PI); p.squash = 0.07f;
            p.hip = {-10, 0, 35}; p.chest = {15, 0, 33}; p.head = {28, 0, 49}; p.headPitch = -0.25f; p.fl = {36, 6, 20}; p.fr = {36, -6, 20};
        } else if (u < 4.6f) {      // got it
            const float b = sin(t * 12) * 1.3f;
            p.hip = {-13, 0, 36}; p.chest = {15, 0, 21}; p.head = {25, 0, 38 + b}; p.headPitch = -0.3f + b * 0.04f; p.headRoll = sin(t * 6) * 0.12f;
            p.fl = {42, 6, 7}; p.fr = {42, -6, 7}; p.squash = u < 3.25f ? -0.1f : 0; p.tailSide = sin(t * 11) * 0.5f;
        } else {
            p.hip = {-14, 0, 28}; p.chest = {6, 0, 29}; p.head = {17, 0, 51}; p.headRoll = 0.2f; p.headPitch = -0.1f; p.fl = {24, 7, 5}; p.fr = {20, -7, 5};
        }
        break;
    }
    case Plaything::feather: {
        const float c = t / 0.7f, q = frac(c);
        const bool jump = int(c) % 4 == 3, left = y > 0;
        p.hip = {-9, 0, 18}; p.chest = {3, 0, 38}; p.head = {9, y * 0.18f, 63}; p.hipR = 18; p.chestR = 14;
        p.fl = {13, 6, 5}; p.fr = {13, -6, 5}; p.hl = {3, 11, 5}; p.hr = {3, -11, 5}; p.headYaw = y * 0.03f; p.headPitch = 0.1f + (z - 47) * 0.02f; p.headRoll = y * 0.01f;
        if (jump && q < 0.6f) {
            const float k = sin(q / 0.6f * PI);
            p.lift = 9 * k; p.hip.z += 8 * k; p.squash = 0.06f * k; p.fl = {31, y + 5, z - 8}; p.fr = {31, y - 5, z - 8};
        } else {
            const V3 to = q < 0.45f ? V3{30, y, z - 6 + 6 * cos(q / 0.45f * PI)} : V3{23, left ? 8.0f : -8.0f, 27};
            (left ? p.fl : p.fr) = to;
        }
        break;
    }
    case Plaything::fish: {
        const float u = std::fmod(t, 6.4f);
        if (u < 2.1f) {
            const float q = frac(u / 0.7f);
            const bool left = int(u / 0.7f) % 2 == 0;
            crouch(p); p.head.z += (z - 6) * 0.35f; p.headPitch = -0.3f + (z - 6) * 0.025f;
            const V3 paw = q < 0.25f ? V3{38, left ? 3.0f : -3.0f, 9} : V3{28, left ? 7.0f : -7.0f, 5 + 14 * smooth((q - 0.6f) / 0.3f)};
            (left ? p.fl : p.fr) = paw;
        } else if (u < 5.4f) {      // on its back, hugging and kicking
            const float k = sin(t * 15) * 6;
            p.rollX = PI * 0.92f; p.lift = 2; p.hip = {-16, 0, 33}; p.chest = {12, 0, 34}; p.head = {31, 0, 33}; p.headPitch = -0.6f; p.headYaw = 0.3f;
            p.fl = {13, 9, -4}; p.fr = {13, -9, -4}; p.hl = {-15 + k, 7, -2}; p.hr = {-15 - k, -7, -2}; p.tailUp = 0; p.tailCurl = 0.03f; p.tailBase = {-13, 0, 0};
        } else {
            crouch(p);
        }
        break;
    }
    default: {
        float a, q;
        bool high;
        bat(t, a, q, high);
        crouch(p); p.head.y = y * 0.3f; p.headYaw = y * 0.035f; p.headRoll = -y * 0.008f;
        if (high) {
            p.head.z += (z - 8) * 0.3f;
            p.headPitch += (z - 8) * 0.022f;
        }
        const V3 hit{36, a * (12 - 10 * min(1.0f, q / 0.25f)), 11}, wait{30, -a * 13, 7 + 11 * smooth((q - 0.45f) / 0.3f)};
        if (q < 0.35f)
            (a > 0 ? p.fl : p.fr) = hit;
        if (q > 0.45f)
            (a > 0 ? p.fr : p.fl) = wait;
        break;
    }
    }
}

bool toyHappy(Plaything toy, float t)
{
    if (toy == Plaything::mouse)
        return std::fmod(t, 5.6f) > 3.2f && std::fmod(t, 5.6f) < 4.6f;
    return toy == Plaything::fish && std::fmod(t, 6.4f) > 2.6f && std::fmod(t, 6.4f) < 5.3f;
}

Plaything pickToy(Plaything toy)
{
    constexpr Plaything real[] = {Plaything::yarn, Plaything::mouse, Plaything::feather, Plaything::fish};
    if (toy == Plaything::any)
        return real[std::min(3, int(random(0, 4)))];
    return toy == Plaything::none ? Plaything::yarn : toy;
}

Plaything readToy(const std::string &name)
{
    const char *names[] = {"none", "any", "yarn", "mouse", "feather", "fish"};
    for (int i = 0; i < 6; i++)
        if (name == names[i])
            return Plaything(i);
    return Plaything::yarn;
}

} // namespace cat
