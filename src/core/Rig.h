// A pose turned into rounded bones on the screen, for the shader. Port of windows/Rig.cs.
#pragma once

#include "Pose.h"
#include "Style.h"

#include <vector>

namespace cat {

// The canvas: 240 x 220 units, the ground point of the cat at (120, 58), y up.
constexpr float kCanvasW = 240, kCanvasH = 220, kOriginX = 120, kOriginY = 58;
constexpr int kMaxPrims = 100;

// One rounded bone, already projected. Same layout as `Prim` in cat.frag.
struct Prim {
    V4 a, b;        // x, y, depth, radius
    V4 sh;          // shadow end points on the ground
    V4 up;          // "back of the cat" direction in view space, w = blend softness
    V4 info;        // part, t0, t1, which ear (1 or -1)
};

// Same layout as the `Frame` block in cat.frag.
struct Uniforms {
    V4 view, headC, headF, headL, headU, fur, fur2, eye, pupil, outline, line, inner, acc;
    V4 p1;          // pattern, outline width, eye mode, eye open
    V4 p2;          // mouth, spinner (-1 = none), nose, eye size
    V4 p3;          // shadow alpha, pupil size, animal, unused
};

struct RigFrame {
    std::vector<Prim> prims;
    Uniforms u;
    V2 head, earTop, paw;       // where effects go
};

// Where a point on the ground ends up on the canvas, relative to the cat's feet.
V2 projectGround(float x, float y);

RigFrame buildRig(const Pose &pose, const Style &style, float heading, EyeMode eyes, float spinner, float time, float shadow = 1);

} // namespace cat
