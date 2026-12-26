// What makes one character look different from another. Port of windows/Style.cs.
// Field names match the Mac and Windows styles.json. The picture (emoji) character is not ported yet.
#pragma once

#include "Maths.h"

#include <string>
#include <vector>

namespace cat {

enum class Animal { cat, fox, bunny, bear, dog, picture };
enum class Pattern { solid, tabby, tuxedo, patches, points, spots };
enum class Accessory { none, collar, bow, santa };

struct Style {
    std::string id, name = "Midnight";
    Animal animal = Animal::cat;
    Pattern pattern = Pattern::solid;
    std::string fur = "050505", fur2 = "2A2A2A", eye = "E5B437", pupil = "050505";   // colours are "RRGGBB"
    float pupilSize = 0.68f, eyeSize = 1;
    std::string outline = "FAFAF7";
    float outlineWidth = 1;
    std::string inner = "161616";
    bool nose = false;
    std::string accent = "E5B437";     // hearts and stars
    Accessory accessory = Accessory::none;
    std::string accessoryColor = "D8392F";
    float chub = 1, head = 1, ears = 1, tail = 1, fluff = 1;
    std::string word = "MEOW!";         // in the speech bubble; saved in English, as in the original
};

const std::vector<Style> &builtinStyles();
V4 colour(const std::string &hex);

} // namespace cat
