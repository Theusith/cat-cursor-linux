#pragma once

#include "core/Rig.h"

#include <QImage>
#include <QPointF>
#include <QString>

// The hand-drawn extras around the character: speech bubble, Zzz, hearts, stars, tap marks, and the
// toy it plays with. Port of windows/Effects.cs.
namespace effects {

// What the extras need to know about the moment, besides the shapes in the RigFrame.
struct Moment {
    cat::Act act = cat::Act::idle;
    float t = 0;                    // seconds into the move
    float heading = -2.3f;
    float loudness = 0.7f;          // of the meow
    cat::Plaything toy = cat::Plaything::yarn;
    float toyTime = 0, toyShow = 0;
};

bool active(const Moment &moment);

// The word in the speech bubble: the built-in ones in Portuguese, others as typed.
QString says(const std::string &word);

// A see-through picture of `size` pixels with the extras on it. The bottom left corner of the cat's
// canvas is `origin` pixels right of and above the bottom left corner of the picture, and `scale` is
// pixels per canvas unit.
QImage picture(const Moment &moment, const cat::RigFrame &frame, const cat::Style &style,
               QSize size, QPointF origin, float scale, float opacity = 1);

} // namespace effects
