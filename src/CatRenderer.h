#pragma once

#include "core/Rig.h"

#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLTextureBlitter>
#include <QImage>
#include <QOpenGLVertexArrayObject>
#include <QPoint>
#include <QPointF>
#include <QSize>
#include <QString>

// Draws one frame of the cat with cat.frag. Lives in one OpenGL context, which must be current
// for every call, the destructor included.
class CatRenderer : protected QOpenGLExtraFunctions
{
public:
    ~CatRenderer();
    bool init(QString *error);

    // `origin` is the bottom left corner of the cat's canvas, in pixels from the bottom left of the
    // target; `scale` is pixels per canvas unit. The target should be cleared first.
    void draw(const cat::RigFrame &frame, QSize target, QPointF origin, float scale, float opacity = 1);

    // Lays a picture (RGBA, premultiplied) over what is there, its bottom left corner at `corner`,
    // counted as for draw().
    void over(const QImage &picture, QSize target, QPoint corner);

private:
    QOpenGLShaderProgram m_program;
    QOpenGLVertexArrayObject m_vao;
    GLuint m_buffers[2] = {0, 0};       // Frame, Bones
    QOpenGLTextureBlitter m_blitter;
    GLuint m_texture = 0;
};
