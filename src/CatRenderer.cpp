#include "CatRenderer.h"

#include <QVector2D>

#include <algorithm>
#include <cmath>

CatRenderer::~CatRenderer()
{
    if (m_buffers[0])
        glDeleteBuffers(2, m_buffers);
    if (m_texture)
        glDeleteTextures(1, &m_texture);
    if (m_blitter.isCreated())
        m_blitter.destroy();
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
    if (!m_blitter.create()) {
        *error = QStringLiteral("QOpenGLTextureBlitter não pôde ser criado.");
        return false;
    }
    glGenTextures(1, &m_texture);
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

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

void CatRenderer::over(const QImage &picture, QSize target, QPoint corner)
{
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, picture.width(), picture.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, picture.constBits());
    glBindTexture(GL_TEXTURE_2D, 0);

    glViewport(0, 0, target.width(), target.height());
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    const QRectF where(corner.x(), target.height() - corner.y() - picture.height(), picture.width(), picture.height());
    m_blitter.bind();
    m_blitter.blit(m_texture, QOpenGLTextureBlitter::targetTransform(where, QRect(QPoint(), target)),
                   QOpenGLTextureBlitter::OriginTopLeft);
    m_blitter.release();
    glDisable(GL_BLEND);
}
