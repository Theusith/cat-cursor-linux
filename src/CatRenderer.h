#pragma once

#include "core/Rig.h"

#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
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

private:
    QOpenGLShaderProgram m_program;
    QOpenGLVertexArrayObject m_vao;
    GLuint m_buffers[2] = {0, 0};       // Frame, Bones
};
