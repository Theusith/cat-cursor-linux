#pragma once

#include "CatRenderer.h"
#include "core/Pose.h"

#include <QImage>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QRectF>

#include <functional>
#include <memory>

// Draws one live character, or a still picture of one, without a window: the settings, the icon by
// the clock and the test sheet. Port of the first half of windows/Still.cs. y up, canvas units.
class Still
{
public:
    Still() = default;
    ~Still();

    // False, with the reason in `error`, if the graphics card will not draw off screen.
    bool init(QString *error);

    // The character as it is right now, the whole canvas, with its extras. `scale` is pixels per unit.
    QImage live(const cat::Animator &a, const cat::Style &style, float scale);

    struct Shot {
        cat::Act act = cat::Act::idle;
        float t = 0;
        float heading = -2.3f;
        QRectF crop{0, 0, cat::kCanvasW, cat::kCanvasH};
        float shadow = 1;
        cat::Plaything toy = cat::Plaything::yarn;
        std::function<void(cat::Pose &)> tweak;     // a last change to the pose
    };
    // A still picture, `scale` pixels per unit.
    QImage image(const cat::Style &style, const Shot &shot, float scale);

    // Just the head, for the icon by the clock.
    QImage head(const cat::Style &style, int px);
    // The head in a round badge, for the settings.
    QImage badge(const cat::Style &style, int px);
    // The program's own icon: the character on a rounded square.
    QImage appIcon(const cat::Style &style, int px);

private:
    QImage draw(const cat::RigFrame &frame, QSize size, QPointF origin, float scale);

    std::unique_ptr<QOpenGLContext> m_context;
    std::unique_ptr<QOffscreenSurface> m_surface;
    std::unique_ptr<CatRenderer> m_renderer;
};
