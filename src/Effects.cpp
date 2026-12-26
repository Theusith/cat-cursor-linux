#include "Effects.h"

#include "ToyArt.h"

#include <QFont>
#include <QHash>
#include <QPainter>
#include <QPainterPath>

#include <cmath>

namespace effects {

namespace {

const QColor kWhite(0xFA, 0xFA, 0xF7);
const QColor kYarn(0xC2, 0x3A, 0x54);

float sinf(double x) { return float(std::sin(x)); }
float cosf(double x) { return float(std::cos(x)); }

QColor fade(QColor c, double k)
{
    c.setAlpha(int(c.alpha() * std::clamp(k, 0.0, 1.0)));
    return c;
}

QColor grey(double w, double k)
{
    const int v = int(w * 255);
    return fade(QColor(v, v, v), k);
}

QColor rgb(const std::string &hex)
{
    const cat::V4 c = cat::colour(hex);
    return QColor::fromRgbF(c.x, c.y, c.z);
}

QPen round(const QColor &c, qreal width)
{
    return QPen(c, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
}

void line(QPainter &g, QPointF a, QPointF b, const QColor &c, qreal width, const QColor &halo)
{
    g.setPen(round(halo, width + 2.4));
    g.drawLine(a, b);
    g.setPen(round(c, width));
    g.drawLine(a, b);
}

void shape(QPainter &g, const QPainterPath &p, const QColor &c, const QColor &halo)
{
    g.strokePath(p, round(halo, 2.4));
    g.fillPath(p, c);
}

// One ring of the speech bubble, with a second, looser stroke on the big one.
void oval(QPainter &g, QRectF r, qreal width, double alpha)
{
    g.setPen(Qt::NoPen);
    g.setBrush(fade(Qt::white, alpha));
    g.drawEllipse(r);
    g.setBrush(Qt::NoBrush);
    g.setPen(round(grey(0.04, alpha), width));
    g.drawEllipse(r);
    if (r.width() > 30) {
        g.setPen(round(grey(0.04, alpha), width * 0.55));
        g.drawEllipse(r.adjusted(-0.6, 1, 0.6, -1).translated(1.1, -0.8));
    }
}

// Letters as a shape, one unit per point, so that any size can be had by scaling.
QPainterPath letters(const QString &s)
{
    // The first of these that is installed; Qt finds other alphabets by itself.
    QFont font;
    font.setFamilies({QStringLiteral("Comic Sans MS"), QStringLiteral("Comic Neue"), QStringLiteral("Noto Sans")});
    font.setBold(true);
    font.setPixelSize(100);
    font.setHintingPreference(QFont::PreferNoHinting);
    QPainterPath p;
    p.addText(0, 0, font, s);
    p.setFillRule(Qt::WindingFill);
    return p;
}

qreal textWidth(const QString &s, qreal size)
{
    return letters(s).boundingRect().width() * size / 100;
}

// Centred on (x, y). `tilt` is in radians.
void text(QPainter &g, const QString &s, qreal x, qreal y, qreal size, const QColor &c, const QColor &halo, qreal tilt)
{
    if (s.isEmpty() || c.alpha() == 0)
        return;
    const QPainterPath p = letters(s);
    g.save();
    g.translate(x, y);
    g.rotate(tilt * 57.3);
    g.scale(size / 100, -size / 100);       // the letters are drawn with y down
    g.translate(-p.boundingRect().center());
    if (halo.alpha() > 0)
        g.strokePath(p, round(fade(halo, c.alphaF() * 0.9), 100 * 0.2));
    g.fillPath(p, c);
    g.restore();
}

void heart(QPainter &g, float x, float y, float r, const QColor &c, const QColor &halo)
{
    const auto at = [=](float a, float b) { return QPointF(x + a * r, y + b * r); };
    QPainterPath p(at(0, -0.9f));
    p.cubicTo(at(-1.5f, 0.1f), at(-0.8f, 1.25f), at(0, 0.5f));
    p.cubicTo(at(0.8f, 1.25f), at(1.5f, 0.1f), at(0, -0.9f));
    p.closeSubpath();
    shape(g, p, c, halo);
}

void star(QPainter &g, float x, float y, float r, const QColor &c, const QColor &halo)
{
    QPainterPath p;
    for (int i = 0; i < 10; i++) {
        const double q = i / 10.0 * 2 * cat::PI + cat::PI / 2;
        const float k = i % 2 == 0 ? r : r * 0.48f;
        const QPointF at(x + cosf(q) * k, y + sinf(q) * k);
        if (i == 0)
            p.moveTo(at);
        else
            p.lineTo(at);
    }
    p.closeSubpath();
    shape(g, p, c, halo);
}

// The word in the bubble. The built-in words are shown in Portuguese; others are left as typed.
QString says(const std::string &word)
{
    static const QHash<QString, QString> known = {
        {QStringLiteral("MEOW!"), QStringLiteral("MIAU!")},   {QStringLiteral("YIP!"), QStringLiteral("YIP!")},
        {QStringLiteral("SQUEAK!"), QStringLiteral("QUIC!")}, {QStringLiteral("ROAR!"), QStringLiteral("GRRR!")},
        {QStringLiteral("WOOF!"), QStringLiteral("AU AU!")},  {QStringLiteral("HEY!"), QStringLiteral("EI!")},
        {QStringLiteral("RIBBIT!"), QStringLiteral("CROAC!")},
    };
    const QString w = QString::fromStdString(word);
    return known.value(w, w);
}

// In canvas units, y up.
void draw(QPainter &g, const Moment &m, const cat::RigFrame &f, const cat::Style &style)
{
    using cat::Act;
    const float t = m.t, hx = f.head.x, hy = f.head.y, top = f.earTop.y;
    const QColor accent = rgb(style.accent);
    if (m.toyShow > 0.02f)
        toyart::draw(g, m.toy, m.toyTime, m.heading, m.toyShow, kYarn);
    switch (m.act) {
    case Act::leftPaw: case Act::rightPaw: case Act::bothPaws: {
        const float k = (t - 0.09f) / 0.3f;
        if (k <= 0 || k >= 1)
            break;
        const double way = std::atan2(std::sin(double(m.heading)) * 0.42, std::cos(double(m.heading)));
        for (int i = -2; i <= 2; i++) {
            const double q = way + i * 0.5;
            const float r0 = 9 + 7 * k, r1 = r0 + 7 * (1 - k * 0.6f), ux = cosf(q), uy = sinf(q) * 0.75f;
            line(g, {f.paw.x + ux * r0, f.paw.y + uy * r0}, {f.paw.x + ux * r1, f.paw.y + uy * r1},
                 grey(0.1, 1 - k), 1.7, fade(kWhite, 0.8 * (1 - k)));
        }
        break;
    }
    case Act::sleep:
        if (t <= 1.2f)
            break;
        for (int i = 0; i < 3; i++) {
            const float k = std::fmod((t - 1.2f) / 2.7f + i / 3.0f, 1.0f);
            text(g, QStringLiteral("Z"), hx + 12 + 17 * k + sinf(k * 7) * 2, top + 2 + 36 * k, 9 + 9 * k,
                 grey(0.15, std::min(1.0f, k * 6) * (1 - k)), kWhite, 0.15);
        }
        break;
    case Act::meow: {
        const float pop = std::min(1.0f, t / 0.13f), gone = std::max(0.0f, (t - 0.88f) / 0.22f),
                    size = (0.62f + 0.5f * m.loudness) * (pop < 1 ? pop * 1.12f : 1) * (1 - gone * 0.35f), al = 1 - gone;
        if (size <= 0.05f)
            break;
        const QString word = says(style.word);
        const float left = std::cos(double(m.heading)) > 0.2 ? 1 : -1;
        const float w = std::max(60.0f, float(textWidth(word, 23)) + 28), half = w / 2 * size;
        const float x = std::min(std::max(hx + left * 26, half + 4), cat::kCanvasW - half - 4),
                    y = std::min(top + 24, cat::kCanvasH - 21);
        g.save();
        g.translate(x, y);
        g.scale(size, size);
        for (const auto &[dx, dy, r] : {std::tuple(-left * 14, -24.0f, 4.2f), std::tuple(-left * 18, -32.0f, 2.6f)})
            oval(g, QRectF(dx - r, dy - r * 0.85f, 2 * r, 1.7f * r), 2, al);
        g.rotate((sinf(t * 18) * 0.02f + 0.02f) * 57.3f);
        oval(g, QRectF(-w / 2, -17, w, 34), 3, al);
        text(g, word, 0, 0, 23, grey(0.04, al), Qt::transparent, 0.03);
        g.restore();
        break;
    }
    case Act::purr: {
        for (int i = 0; i < 4; i++) {
            const float k = t / 1.5f - i * 0.16f;
            if (k <= 0 || k >= 1)
                continue;
            heart(g, hx + (i % 2 == 0 ? 1 : -1) * (17 + i * 4) + sinf(k * 8) * 2, top - 8 + 34 * k,
                  5.5f + i % 3 * 1.6f, fade(accent, 1 - k * k), fade(kWhite, 1 - k * k));
        }
        const float v = sinf(t * 45);
        for (const int side : {-1, 1}) {
            for (int i = 0; i < 2; i++) {
                const float x = 120 + side * ((i == 0 ? 46 : 51) + v), c = x + side * 10 / 3.0f;
                QPainterPath p(QPointF(x, 82));
                p.cubicTo(c, 89.3, c, 96.7, x, 104);
                g.strokePath(p, round(grey(0.45, i == 0 ? 0.75 : 0.35), 1.6));
            }
        }
        break;
    }
    case Act::fall: {
        if (t <= 0.8f)
            break;
        const double al = std::min(1.0, (t - 0.8) * 5) * std::min(1.0, std::max(0.0, (2.6 - t) * 4));
        for (int i = 0; i < 5; i++) {
            const double q = i / 5.0 * 2 * cat::PI + t * 4;
            star(g, hx + cosf(q) * 23, hy + 27 + sinf(q) * 7, 4.2f - sinf(q), fade(accent, al), fade(kWhite, al));
        }
        break;
    }
    default:
        break;
    }
}

} // namespace

bool active(const Moment &moment)
{
    using cat::Act;
    if (moment.toyShow > 0.02f)
        return true;
    switch (moment.act) {
    case Act::leftPaw: case Act::rightPaw: case Act::bothPaws: case Act::sleep: case Act::meow: case Act::purr: case Act::fall:
        return true;
    default:
        return false;
    }
}

QImage picture(const Moment &moment, const cat::RigFrame &frame, const cat::Style &style,
               QSize size, QPointF origin, float scale, float opacity)
{
    QImage image(size, QImage::Format_RGBA8888_Premultiplied);
    image.fill(Qt::transparent);
    QPainter g(&image);
    g.setRenderHint(QPainter::Antialiasing);
    g.translate(origin.x(), size.height() - origin.y());
    g.scale(scale, -scale);
    draw(g, moment, frame, style);
    if (opacity < 1) {
        // Fade the finished picture, not each stroke, or the halos would show through.
        g.resetTransform();
        g.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        g.fillRect(image.rect(), QColor(0, 0, 0, int(opacity * 255)));
    }
    return image;
}

} // namespace effects
