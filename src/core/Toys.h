// What the character plays with when it is left alone: where the toy is and how the cat moves
// with it. Port of the behaviour half of windows/Toys.cs; the drawings are in ../ToyArt.cpp.
#pragma once

#include "Pose.h"

#include <string>

namespace cat {

struct Spot {
    V3 p;               // in cat space
    float turn = 0;
    bool back = false;  // facing the other way
};

// Where the toy is after `t` seconds of play. The cat's pose follows the same clock.
Spot toyAt(Plaything toy, float t);

// The pose that goes with the toy.
void toyPose(Plaything toy, Pose &p, float t);

bool toyHappy(Plaything toy, float t);

// The toy to use this time: a real one, also for `any`.
Plaything pickToy(Plaything toy);

// "none", "any", "yarn", "mouse", "feather" or "fish", as in the original's settings. Anything else is yarn.
Plaything readToy(const std::string &name);

} // namespace cat
