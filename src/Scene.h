#pragma once

#include "Effects.h"
#include "core/Rig.h"

#include <QRectF>

// One moment of the cat on the screen.
struct Scene {
    cat::RigFrame frame;
    effects::Moment moment;
    cat::Style style;
    QRectF canvas;          // where the cat's canvas goes, in logical pixels across all screens
    float opacity = 1;
};
