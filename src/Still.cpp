#include "Still.h"

#include "Effects.h"

#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions>
#include <QPainter>

#include <algorithm>

Still::~Still()
{
    // The renderer must go while its context is the current one.
    if (m_context && m_context->makeCurrent(m_surface.get())) {
        m_renderer.reset();
        m_context->doneCurrent();
    }
}

bool Still::init(QString *error)
{
    m_context = std::make_unique<QOpenGLContext>();
    if (!m_context->create()) {
        *error = QStringLiteral("Não foi possível criar o contexto OpenGL.");
        return false;
    }
    m_surface = std::make_unique<QOffscreenSurface>();
    m_surface->setFormat(m_context->format());      // must match, or the context cannot use it
    m_surface->create();
    if (!m_context->makeCurrent(m_surface.get())) {
        *error = QStringLiteral("O contexto OpenGL não aceitou a superfície fora da tela.");
        return false;
    }
    m_renderer = std::make_unique<CatRenderer>();
    if (!m_renderer->init(error)) {
        m_renderer.reset();
        return false;
    }
    m_context->doneCurrent();
    return true;
}

QImage Still::draw(const cat::RigFrame &frame, QSize size, QPointF origin, float scale)
{
    if (!m_renderer || !m_context->makeCurrent(m_surface.get())) {
        QImage empty(size, QImage::Format_ARGB32_Premultiplied);
        empty.fill(Qt::transparent);
        return empty;
    }
    QOpenGLFramebufferObject target(size);
    target.bind();
    QOpenGLFunctions *gl = m_context->functions();
    gl->glClearColor(0, 0, 0, 0);
    gl->glClear(GL_COLOR_BUFFER_BIT);
    m_renderer->draw(frame, size, origin, scale);
    QImage picture = target.toImage();
    target.release();
    m_context->doneCurrent();
    return picture;
}

QImage Still::live(const cat::Animator &a, const cat::Style &style, float scale)
{
    const QSize size(int(cat::kCanvasW * scale), int(cat::kCanvasH * scale));
    const float spinner = a.act == cat::Act::loading ? cat::frac(a.time * 1.1f) : -1;
    const cat::RigFrame frame = cat::buildRig(a.pose, style, a.heading + a.spin(), a.eyes(), spinner, a.time);
    QImage picture = draw(frame, size, {0, 0}, scale);
    const effects::Moment moment{a.act, a.t, a.heading, a.loudness, a.toy, a.toyTime, a.toyShow};
    if (effects::active(moment))
        QPainter(&picture).drawImage(0, 0, effects::picture(moment, frame, style, size, {0, 0}, scale));
    return picture;
}

QImage Still::image(const cat::Style &style, const Shot &shot, float scale)
{
    const QSize size(std::max(1, int(shot.crop.width() * scale)), std::max(1, int(shot.crop.height() * scale)));
    const QPointF origin(-shot.crop.x() * scale, -shot.crop.y() * scale);
    cat::Animator a;
    a.heading = shot.heading;
    if (shot.act == cat::Act::walk) a.gait = 1.6f;
    else if (shot.act == cat::Act::run) a.gait = 2.6f;
    a.toys = shot.toy;
    a.play(shot.act);
    a.seek(shot.t);
    cat::Pose pose = a.pose;
    if (shot.tweak)
        shot.tweak(pose);
    const float spinner = shot.act == cat::Act::loading ? cat::frac(shot.t) : -1;
    const cat::RigFrame frame = cat::buildRig(pose, style, shot.heading + a.spin(), a.eyes(), spinner, shot.t, shot.shadow);
    QImage picture = draw(frame, size, origin, scale);
    const effects::Moment moment{a.act, a.t, a.heading, a.loudness, a.toy, a.toyTime, a.toyShow};
    if (effects::active(moment))
        QPainter(&picture).drawImage(0, 0, effects::picture(moment, frame, style, size, origin, scale));
    return picture;
}

QImage Still::head(const cat::Style &style, int px)
{
    const float side = style.animal == cat::Animal::bunny ? 106 : 78;
    Shot shot;
    shot.act = cat::Act::sit;
    shot.heading = -1.75f;
    shot.crop = QRectF(120 - side / 2, 92, side, side);
    shot.shadow = 0;
    shot.tweak = [](cat::Pose &p) { p.headPitch = 0.3f; p.headRoll = 0.1f; p.eyeOpen = 1; p.earBack = 0; };
    return image(style, shot, px / side + 0.0001f);
}

QImage Still::badge(const cat::Style &style, int px)
{
    const float side = style.animal == cat::Animal::bunny ? 124 : 96, y = style.animal == cat::Animal::bunny ? 78 : 74;
    Shot shot;
    shot.act = cat::Act::sit;
    shot.heading = -1.75f;
    shot.crop = QRectF(120 - side / 2, y, side, side);
    shot.shadow = 0;
    shot.tweak = [](cat::Pose &p) { p.headPitch = 0.3f; p.headRoll = 0.1f; p.eyeOpen = 1; p.earBack = 0; p.tailSide = 0; p.tailUp = 0; };
    const QImage face = image(style, shot, px / side + 0.0001f);

    QImage round(px, px, QImage::Format_ARGB32_Premultiplied);
    round.fill(Qt::transparent);
    QPainter painter(&round);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0xD9, 0x56, 0x6D));
    painter.drawEllipse(QRectF(0, 0, px, px));
    painter.setBrush(QBrush(face));
    painter.drawEllipse(QRectF(0, 0, px, px));
    return round;
}

QImage Still::appIcon(const cat::Style &style, int px)
{
    const float side = style.animal == cat::Animal::bunny ? 132 : 95;
    Shot shot;
    shot.act = cat::Act::sit;
    shot.heading = -1.85f;
    shot.crop = QRectF(120 - side / 2, 80, side, side);
    shot.shadow = 0;
    shot.tweak = [](cat::Pose &p) { p.headRoll = 0.1f; p.headPitch = 0.3f; p.tailSide = 0; p.tailUp = 0; p.eyeOpen = 1; p.earBack = 0; };
    const QImage face = image(style, shot, px / side + 0.0001f);

    QImage icon(px, px, QImage::Format_ARGB32_Premultiplied);
    icon.fill(Qt::transparent);
    QPainter painter(&icon);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    const qreal margin = px * 0.02, width = px - 2 * margin, corner = width * 0.45 / 2;
    QLinearGradient ground(0, 0, 0, px);
    ground.setColorAt(0, QColor(0xDE, 0x5F, 0x76));
    ground.setColorAt(1, QColor(0xA9, 0x2C, 0x46));
    painter.setBrush(ground);
    painter.drawRoundedRect(QRectF(margin, margin, width, width), corner, corner);
    painter.setBrush(QBrush(face));
    painter.drawRoundedRect(QRectF(margin, margin, width, width), corner, corner);
    return icon;
}
