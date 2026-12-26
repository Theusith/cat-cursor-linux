#include "Sheet.h"

#include "CatRenderer.h"
#include "Effects.h"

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
QImage still(CatRenderer &renderer, QOpenGLFramebufferObject &target, const cat::Style &style, cat::Act act, float t,
             cat::Plaything toy = cat::Plaything::yarn)
{
    cat::Animator a;
    a.toys = toy;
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
    QImage picture = target.toImage();
    const effects::Moment moment{act, a.t, -2.3f, a.loudness, a.toy, a.toyTime, a.toyShow};
    if (effects::active(moment))
        QPainter(&picture).drawImage(0, 0, effects::picture(moment, frame, style, picture.size(), {0, 0}, kScale));
    return picture;
}

// What is needed to draw without a window. The renderer goes first, while the context is current.
struct Offscreen {
    QOpenGLContext context;
    QOffscreenSurface surface;
    CatRenderer renderer;

    bool init(QString *error)
    {
        if (!context.create()) {
            *error = QStringLiteral("Não foi possível criar o contexto OpenGL.");
            return false;
        }
        surface.setFormat(context.format());    // must match, or the context cannot use it
        surface.create();
        if (!context.makeCurrent(&surface)) {
            *error = QStringLiteral("O contexto OpenGL não aceitou a superfície fora da tela.");
            return false;
        }
        return renderer.init(error);
    }
};

} // namespace

QList<QImage> headPictures(int px)
{
    QList<QImage> heads;
    QString error;
    Offscreen offscreen;
    if (!offscreen.init(&error))
        return heads;
    QOpenGLFramebufferObject target(px, px);
    for (const cat::Style &style : cat::builtinStyles()) {
        // The square around the head, in canvas units, as Still.Head in windows/Still.cs.
        const float side = style.animal == cat::Animal::bunny ? 106 : 78, scale = px / side;
        cat::Animator a;
        a.play(cat::Act::sit);
        a.seek(0);
        cat::Pose pose = a.pose;
        pose.headPitch = 0.3f;
        pose.headRoll = 0.1f;
        pose.eyeOpen = 1;
        pose.earBack = 0;
        const cat::RigFrame frame = cat::buildRig(pose, style, -1.75f + a.spin(), a.eyes(), -1, 0, 0);
        target.bind();
        QOpenGLFunctions *gl = offscreen.context.functions();
        gl->glClearColor(0, 0, 0, 0);
        gl->glClear(GL_COLOR_BUFFER_BIT);
        offscreen.renderer.draw(frame, target.size(), {-(120 - side / 2) * scale, -92 * scale}, scale);     // 92: from the canvas bottom
        heads << target.toImage();
    }
    target.release();
    return heads;
}

bool writeSheet(const QString &file, QString *error)
{
    Offscreen offscreen;
    if (!offscreen.init(error))
        return false;
    CatRenderer &renderer = offscreen.renderer;
    QOpenGLFramebufferObject target(kCell);

    using cat::Act;
    const std::pair<Act, float> moves[] = {
        {Act::idle, 0}, {Act::walk, 0.3f}, {Act::run, 0.2f}, {Act::sit, 1}, {Act::loading, 0.3f}, {Act::sleep, 3},
        {Act::wake, 0.4f}, {Act::leftPaw, 0.16f}, {Act::rightPaw, 0.03f}, {Act::bothPaws, 0.16f}, {Act::drag, 0.4f}, {Act::fall, 1.5f},
        {Act::purr, 0.5f}, {Act::stretch, 0.6f}, {Act::meow, 0.4f}, {Act::roll, 1.12f},     // the face is up here
    };
    const auto &styles = cat::builtinStyles();
    const std::pair<cat::Plaything, const char *> toys[] = {
        {cat::Plaything::yarn, "yarn"}, {cat::Plaything::mouse, "mouse"}, {cat::Plaything::feather, "feather"}, {cat::Plaything::fish, "fish"},
    };
    const int before = int(styles.size() + std::size(moves)), padding = (kColumns - before % kColumns) % kColumns;
    const int cells = before + padding + int(std::size(toys)) * kColumns, rows = cells / kColumns;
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
    cell += padding;
    for (const auto &[toy, name] : toys)
        for (int i = 0; i < kColumns; i++)      // a new character for each toy, as in docs/toys.png
            put(still(renderer, target, styles[toy == cat::Plaything::yarn ? 1 : toy == cat::Plaything::mouse ? 0 : 4],
                      Act::play, 0.2f + i * 0.95f, toy),
                QString::fromLatin1(name));
    painter.end();
    target.release();

    if (!sheet.save(file)) {
        *error = QStringLiteral("Não foi possível gravar ") + file;
        return false;
    }
    return true;
}
