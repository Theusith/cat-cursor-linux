#include "Sheet.h"

#include "Still.h"

#include <QDir>
#include <QImage>
#include <QPainter>

#include <algorithm>
#include <iterator>
#include <utility>

namespace {

constexpr float kScale = 1;
constexpr int kColumns = 6;
const QSize kCell(int(cat::kCanvasW * kScale), int(cat::kCanvasH * kScale));

} // namespace

bool writeSheet(const QString &file, QString *error)
{
    Still drawing;
    if (!drawing.init(error))
        return false;
    const auto still = [&drawing](const cat::Style &style, cat::Act act, float t, cat::Plaything toy = cat::Plaything::yarn) {
        Still::Shot shot;
        shot.act = act;
        shot.t = t;
        shot.toy = toy;
        return drawing.image(style, shot, kScale);
    };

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
        put(still(style, Act::idle, 0), QString::fromStdString(style.name));
    const char *names[] = {"idle", "walk", "run", "sit", "loading", "sleep", "wake", "leftPaw", "rightPaw", "bothPaws", "drag", "fall", "purr", "stretch", "meow", "roll"};
    for (const auto &[act, t] : moves)
        put(still(styles.front(), act, t), QString::fromLatin1(names[int(act)]));
    cell += padding;
    for (const auto &[toy, name] : toys)
        for (int i = 0; i < kColumns; i++)      // a new character for each toy, as in docs/toys.png
            put(still(styles[toy == cat::Plaything::yarn ? 1 : toy == cat::Plaything::mouse ? 0 : 4],
                      Act::play, 0.2f + i * 0.95f, toy),
                QString::fromLatin1(name));
    painter.end();

    if (!sheet.save(file)) {
        *error = QStringLiteral("Não foi possível gravar ") + file;
        return false;
    }
    return true;
}

bool writeIcons(const QString &theme, QString *error)
{
    Still drawing;
    if (!drawing.init(error))
        return false;
    for (const int px : {16, 22, 24, 32, 48, 64, 128, 256}) {
        // Small ones are drawn large and shrunk, which keeps the edges smooth.
        const QImage icon = drawing.appIcon(cat::builtinStyles().front(), std::max(px * 4, 256))
                                .scaled(px, px, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        const QString folder = theme + QStringLiteral("/%1x%1/apps").arg(px);
        if (!QDir().mkpath(folder) || !icon.save(folder + QStringLiteral("/catcursor.png"))) {
            *error = QStringLiteral("Não foi possível gravar o ícone em ") + folder;
            return false;
        }
    }
    return true;
}

