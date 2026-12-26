#pragma once

#include "core/Pose.h"

#include <QColor>

class QPainter;

// The drawings of the toys. Port of the drawing half of windows/Toys.cs. Canvas units, y up.
namespace toyart {

// The toy where it is in the cat's play, with its shadow. `show` grows from 0 to 1 as it pops in.
void draw(QPainter &g, cat::Plaything toy, float time, float heading, float show, const QColor &yarn);

// One toy around (0, 0), about 26 units wide.
void paint(QPainter &g, cat::Plaything toy, float time, const QColor &yarn);

} // namespace toyart
