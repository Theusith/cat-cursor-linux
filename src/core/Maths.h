// Small vector types and float helpers. Port of windows/Maths.cs.
// Everything ported lives in namespace `cat`, so these names hide the ones from <cmath>.
#pragma once

#include <algorithm>
#include <cmath>
#include <random>

namespace cat {

constexpr float PI = 3.14159265358979323846f;

inline float sin(float a) { return float(std::sin(double(a))); }
inline float cos(float a) { return float(std::cos(double(a))); }
inline float abs(float a) { return std::fabs(a); }
inline double abs(double a) { return std::fabs(a); }
inline float max(float a, float b) { return std::max(a, b); }
inline double max(double a, double b) { return std::max(a, b); }
inline float min(float a, float b) { return std::min(a, b); }
inline double min(double a, double b) { return std::min(a, b); }
inline float clamp(float x, float a, float b) { return max(a, min(b, x)); }
inline float clamp01(float x) { return clamp(x, 0, 1); }
inline float smooth(float x) { const float t = clamp01(x); return t * t * (3 - 2 * t); }
inline float frac(float x) { return x - float(std::floor(double(x))); }
inline float wrapAngle(float a)
{
    float x = std::fmod(a, 2 * PI);
    if (x > PI)
        x -= 2 * PI;
    if (x < -PI)
        x += 2 * PI;
    return x;
}
inline double hypot(double a, double b) { return std::sqrt(a * a + b * b); }

// The tests turn this on, so that two programs can be compared frame by frame.
inline bool steadyRandom = false;

inline double random(double a, double b)
{
    if (steadyRandom)
        return (a + b) / 2;
    static std::mt19937 generator{std::random_device{}()};
    return a + (b - a) * std::uniform_real_distribution<double>(0, 1)(generator);
}

struct V2 {
    float x = 0, y = 0;
};

struct V3 {
    float x = 0, y = 0, z = 0;

    V3 operator+(V3 b) const { return {x + b.x, y + b.y, z + b.z}; }
    V3 operator-(V3 b) const { return {x - b.x, y - b.y, z - b.z}; }
    V3 operator*(float k) const { return {x * k, y * k, z * k}; }
    V3 &operator+=(V3 b) { return *this = *this + b; }
    float length() const { return float(std::sqrt(double(x * x + y * y + z * z))); }
    V3 unit() const { return *this * (1 / length()); }
    static V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
    static V3 mix(V3 a, V3 b, float t) { return a + (b - a) * t; }
};

struct V4 {
    float x = 0, y = 0, z = 0, w = 0;

    V4() = default;
    V4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
    V4(V3 v, float w) : x(v.x), y(v.y), z(v.z), w(w) {}
};

} // namespace cat
