#include "ToyArt.h"

#include "core/Rig.h"
#include "core/Toys.h"

#include <QPainter>
#include <QPainterPath>
#include <QTransform>

#include <cmath>
#include <initializer_list>

namespace toyart {

namespace {

using cat::Plaything;

QColor rgb(const char *hex, double alpha = 1)
{
    QColor c(QLatin1Char('#') + QLatin1String(hex));
    c.setAlphaF(float(std::clamp(alpha, 0.0, 1.0)));
    return c;
}

QPen round(const QColor &c, qreal width)
{
    return QPen(c, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
}

// The white sticker edge behind a toy.
void edge(QPainter &g, std::initializer_list<QPainterPath> paths)
{
    for (const QPainterPath &p : paths)
        g.strokePath(p, round(rgb("FAFAF7"), 3.6));
}

void fill(QPainter &g, const QPainterPath &p, const QColor &c)
{
    g.fillPath(p, c);
    g.strokePath(p, round(QColor(0, 0, 0, 56), 0.7));
}

void line(QPainter &g, const QPainterPath &p, const QColor &c, qreal width)
{
    g.strokePath(p, round(c, width));
}

QPainterPath oval(qreal x, qreal y, qreal rx, qreal ry)
{
    QPainterPath p;
    p.addEllipse(QRectF(x - rx, y - ry, 2 * rx, 2 * ry));
    return p;
}

QPainterPath straight(qreal x1, qreal y1, qreal x2, qreal y2)
{
    QPainterPath p(QPointF(x1, y1));
    p.lineTo(x2, y2);
    return p;
}

// A bend from a to c, pulled towards b.
QPainterPath arc(QPointF a, QPointF b, QPointF c)
{
    QPainterPath p(a);
    p.quadTo(b, c);
    return p;
}

QPainterPath curve(QPointF a, QPointF b, QPointF c, QPointF d)
{
    QPainterPath p(a);
    p.cubicTo(b, c, d);
    return p;
}

void mouse(QPainter &g, float t)
{
    const float wag = cat::sin(t * 14) * 3, w = 1.2f + cat::abs(cat::cos(t * 9)) * 3.4f;
    const QPainterPath tail = curve({-10, -2}, {-15, -5}, {-18, 5 - wag}, {-23, 1 + wag});
    QPainterPath body = curve({13, -2}, {8, 11}, {-11, 12}, {-11, -4});
    body.cubicTo(-9, -6, 10, -6, 13, -2);
    body.closeSubpath();
    QPainterPath key = straight(-3, 6, -3, 10);      // the winder on its back
    key.addEllipse(QRectF(-3 - w, 10, w, 4.4));
    key.addEllipse(QRectF(-3, 10, w, 4.4));
    const QPainterPath ear = oval(3.5, 6, 3.6, 3.8);
    edge(g, {tail, body, ear, key});
    line(g, tail, rgb("E58B98"), 1.8);
    line(g, key, rgb("D9A02B"), 1.7);
    fill(g, body, rgb("9AA6B5"));
    fill(g, ear, rgb("B9C3CF"));
    fill(g, oval(3.7, 5.8, 2, 2.2), rgb("F0A9B4"));
    fill(g, oval(8, 1.6, 1.2, 1.4), rgb("1D1D1F"));
    fill(g, oval(13, -1.6, 1.4, 1.3), rgb("E58B98"));
}

void feather(QPainter &g, float t)
{
    const float f = cat::sin(t * 11) * 0.06f, turns[] = {-0.62f - f, 0.62f + f, 0};
    QPainterPath vanes[3];
    for (int i = 0; i < 3; i++) {
        const float n = i == 2 ? 19 : 15;
        QPainterPath p = curve({0, 0}, {-6.5, -n * 0.35}, {-4, -n * 0.9}, {0, -n});
        p.cubicTo(4, -n * 0.9, 6.5, -n * 0.35, 0, 0);
        p.closeSubpath();
        vanes[i] = QTransform().rotate(turns[i] * 57.29578).map(p);
    }
    const QPainterPath bead = oval(0, 0, 2.8, 2.8);
    edge(g, {vanes[0], vanes[1], vanes[2], bead});
    const char *colours[] = {"37A6A0", "F0A33A", "E0567A"};
    for (int i = 0; i < 3; i++)
        fill(g, vanes[i], rgb(colours[i]));
    for (const float q : turns)
        line(g, straight(0, 0, cat::sin(q) * 11, -cat::cos(q) * 11), rgb("FFFFFF", 0.7), 0.9);
    fill(g, bead, rgb("7A4B2E"));
}

void fish(QPainter &g, float t)
{
    const float w = cat::sin(t * 13) * 2;
    QPainterPath fin = straight(-8, 0, -16.5, 6.5 + w);
    fin.quadTo(-12.5, w, -16.5, -6.5 + w);
    fin.closeSubpath();
    QPainterPath body = curve({14, 0}, {8, 10.5}, {-4, 9}, {-10, 0});
    body.cubicTo(-4, -9, 8, -10.5, 14, 0);
    body.closeSubpath();
    edge(g, {fin, body});
    fill(g, fin, rgb("F08A4B"));
    fill(g, body, rgb("4FA9D8"));
    for (const float x : {-4.5f, -0.5f, 3.5f})
        line(g, arc({x, 4.6}, {x + 2.6, 0}, {x, -4.6}), rgb("FFFFFF", 0.75), 1.2);
    QPainterPath eye = straight(7.6, 3, 10, 0.6);       // crossed: it is a plush
    eye.moveTo(10, 3);
    eye.lineTo(7.6, 0.6);
    line(g, eye, rgb("1D1D1F"), 1.1);
}

void yarnBall(QPainter &g, const QColor &colour)
{
    const QPainterPath ball = oval(0, 0, 8.5, 8.5), end = curve({6, -6}, {10, -11}, {12, -1}, {17, -5});
    edge(g, {ball, end});
    line(g, end, colour, 1.5);
    fill(g, ball, colour);
    g.save();
    g.setClipPath(ball, Qt::IntersectClip);
    for (const QPainterPath &q : {arc({-2, -8}, {-6, -1}, {-1, 8}), arc({2, -8}, {-1, -1}, {4, 7})})
        line(g, q, rgb("000000", 0.25), 1);
    for (const QPainterPath &q : {arc({-8, 3}, {1, 8}, {8, 1}), arc({-8, -1}, {1, 4}, {8, -2}), arc({-7, -5}, {1, 0}, {7, -5})})
        line(g, q, rgb("FFFFFF", 0.6), 1);
    g.restore();
}

} // namespace

void paint(QPainter &g, Plaything toy, float time, const QColor &yarn)
{
    switch (toy) {
    case Plaything::mouse: mouse(g, time); break;
    case Plaything::feather: feather(g, time); break;
    case Plaything::fish: fish(g, time); break;
    default: yarnBall(g, yarn); break;
    }
}

void draw(QPainter &g, Plaything toy, float time, float heading, float show, const QColor &yarn)
{
    const cat::Spot s = cat::toyAt(toy, time);
    const float h = heading, k = show;
    const auto on = [h](cat::V3 v) {
        return QPointF(120 + v.x * cat::cos(h) - v.y * cat::sin(h), 58 + (v.x * cat::sin(h) + v.y * cat::cos(h)) * 0.42f + v.z * 0.9075f);
    };
    const QPointF p = on(s.p), low = on({s.p.x, s.p.y, 0});
    const float far = std::max(0.4f, 1 - s.p.z / 90), w = toy == Plaything::fish ? 26 : 19;

    g.setPen(Qt::NoPen);
    g.setBrush(QColor(0, 0, 0, int(cat::clamp01(0.15f * k * far) * 255)));
    g.drawEllipse(QRectF(low.x() - w / 2 * far + 2, low.y() - 4, w * far, 6.5 * far));
    g.setBrush(Qt::NoBrush);

    if (toy == Plaything::feather) {        // the string goes up and fades
        const QPointF top(120 + (p.x() - 120) * 0.45, cat::kCanvasH - 4);
        const auto along = [&](double q) { return QPointF(p.x() + (top.x() - p.x()) * q * q, p.y() + (top.y() - p.y()) * q); };
        for (int i = 0; i < 14; i++) {
            g.setPen(round(rgb("8A6A5A", (1 - i / 14.0) * 0.9 * k), 1.3));
            g.drawLine(along(i / 14.0), along((i + 1) / 14.0));
        }
    }
    if (k < 0.02f)
        return;
    g.save();
    g.translate(p);
    g.scale(k * (s.back ? -1 : 1), k);
    g.rotate(s.turn * (cat::cos(h) <= 0 ? -1 : 1) * 57.29578f);
    paint(g, toy, time, yarn);
    g.restore();
}

} // namespace toyart
