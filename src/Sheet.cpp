#include "Sheet.h"

#include "CatRenderer.h"

#include <QImage>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QPainter>

#include <iterator>
#include <utility>

namespace {

constexpr float kScale = 1;
constexpr int kColumns = 6;
const QSize kCell(int(cat::kCanvasW * kScale), int(cat::kCanvasH * kScale));

// One still picture, like Still.Image in windows/Still.cs.
QImage still(CatRenderer &renderer, QOpenGLFramebufferObject &target, const cat::Style &style, cat::Act act, float t)
{
    cat::Animator a;
    if (act == cat::Act::walk) a.gait = 1.6f;
    else if (act == cat::Act::run) a.gait = 2.6f;
    a.play(act);
    a.seek(t);
    const float spinner = act == cat::Act::loading ? cat::frac(t) : -1;
    const cat::RigFrame frame = cat::buildRig(a.pose, style, -2.3f + a.spin(), a.eyes(), spinner, t);

    target.bind();
    QOpenGLFunctions *gl = QOpenGLContext::currentContext()->functions();
    gl->glClearColor(0, 0, 0, 0);
    gl->glClear(GL_COLOR_BUFFER_BIT);
    renderer.draw(frame, target.size(), {0, 0}, kScale);
    return target.toImage();
}

} // namespace

bool writeSheet(const QString &file, QString *error)
{
    QOpenGLContext context;
    if (!context.create()) {
        *error = QStringLiteral("Não foi possível criar o contexto OpenGL.");
        return false;
    }
    QOffscreenSurface surface;
    surface.setFormat(context.format());    // must match, or the context cannot use it
    surface.create();
    if (!context.makeCurrent(&surface)) {
        *error = QStringLiteral("O contexto OpenGL não aceitou a superfície fora da tela.");
        return false;
    }
    CatRenderer renderer;
    if (!renderer.init(error))
        return false;
    QOpenGLFramebufferObject target(kCell);

    using cat::Act;
    const std::pair<Act, float> moves[] = {
        {Act::idle, 0}, {Act::walk, 0.3f}, {Act::run, 0.2f}, {Act::sit, 1}, {Act::loading, 0.3f}, {Act::sleep, 3},
        {Act::wake, 0.4f}, {Act::leftPaw, 0.16f}, {Act::rightPaw, 0.03f}, {Act::bothPaws, 0.16f}, {Act::drag, 0.4f}, {Act::fall, 1.5f},
        {Act::purr, 0.5f}, {Act::stretch, 0.6f}, {Act::meow, 0.4f}, {Act::roll, 1.12f},     // the face is up here
    };
    const auto &styles = cat::builtinStyles();
    const int cells = int(styles.size() + std::size(moves)), rows = (cells + kColumns - 1) / kColumns;
    QImage sheet(kCell.width() * kColumns, kCell.height() * rows, QImage::Format_ARGB32_Premultiplied);
    sheet.fill(QColor(QStringLiteral("#8FA3B8")));      // shows both white edges and black fur
    QPainter painter(&sheet);
    painter.setPen(Qt::black);
    int cell = 0;
    const auto put = [&](const QImage &picture, const QString &label) {
        const QPoint at(cell % kColumns * kCell.width(), cell / kColumns * kCell.height());
        painter.drawImage(at, picture);
        painter.drawText(at + QPoint(8, 16), label);
        cell++;
    };
    for (const cat::Style &style : styles)
        put(still(renderer, target, style, Act::idle, 0), QString::fromStdString(style.name));
    const char *names[] = {"idle", "walk", "run", "sit", "loading", "sleep", "wake", "leftPaw", "rightPaw", "bothPaws", "drag", "fall", "purr", "stretch", "meow", "roll"};
    for (const auto &[act, t] : moves)
        put(still(renderer, target, styles.front(), act, t), QString::fromLatin1(names[int(act)]));
    painter.end();
    target.release();

    if (!sheet.save(file)) {
        *error = QStringLiteral("Não foi possível gravar ") + file;
        return false;
    }
    return true;
}
