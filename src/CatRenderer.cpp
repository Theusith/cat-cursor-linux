#include "CatRenderer.h"

#include <QVector2D>

#include <algorithm>
#include <cmath>

CatRenderer::~CatRenderer()
{
    if (m_buffers[0])
        glDeleteBuffers(2, m_buffers);
}

bool CatRenderer::init(QString *error)
{
    initializeOpenGLFunctions();
    if (!m_program.addShaderFromSourceFile(QOpenGLShader::Vertex, QStringLiteral(":/cat.vert"))
        || !m_program.addShaderFromSourceFile(QOpenGLShader::Fragment, QStringLiteral(":/cat.frag"))
        || !m_program.link()) {
        *error = m_program.log();
        return false;
    }
    m_vao.create();

    const GLuint id = m_program.programId();
    glUniformBlockBinding(id, glGetUniformBlockIndex(id, "Frame"), 0);
    glUniformBlockBinding(id, glGetUniformBlockIndex(id, "Bones"), 1);
    glGenBuffers(2, m_buffers);
    glBindBuffer(GL_UNIFORM_BUFFER, m_buffers[0]);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(cat::Uniforms), nullptr, GL_STREAM_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, m_buffers[1]);
    glBufferData(GL_UNIFORM_BUFFER, cat::kMaxPrims * sizeof(cat::Prim), nullptr, GL_STREAM_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
    return true;
}

void CatRenderer::draw(const cat::RigFrame &frame, QSize target, QPointF origin, float scale, float opacity)
{
    cat::Uniforms u = frame.u;
    const int n = std::min<int>(cat::kMaxPrims, frame.prims.size());
    u.view.z = float(n);

    glBindBuffer(GL_UNIFORM_BUFFER, m_buffers[0]);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof u, &u);
    glBindBuffer(GL_UNIFORM_BUFFER, m_buffers[1]);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, n * sizeof(cat::Prim), frame.prims.data());
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    glViewport(0, 0, target.width(), target.height());
    glEnable(GL_SCISSOR_TEST);
    glScissor(int(std::floor(origin.x())), int(std::floor(origin.y())),
              int(std::ceil(cat::kCanvasW * scale)) + 1, int(std::ceil(cat::kCanvasH * scale)) + 1);
    glDisable(GL_BLEND);

    m_program.bind();
    m_program.setUniformValue("origin", QVector2D(origin));
    m_program.setUniformValue("scale", scale);
    m_program.setUniformValue("opacity", opacity);
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, m_buffers[0]);
    glBindBufferBase(GL_UNIFORM_BUFFER, 1, m_buffers[1]);
    m_vao.bind();
    glDrawArrays(GL_TRIANGLES, 0, 3);
    m_vao.release();
    m_program.release();
    glDisable(GL_SCISSOR_TEST);
}
