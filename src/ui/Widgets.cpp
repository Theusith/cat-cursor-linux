#include "ui/Widgets.h"

#include <QEvent>
#include <QFontMetricsF>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

namespace look {

namespace {

QColor rgb(const std::string &hex)
{
    const cat::V4 c = cat::colour(hex);
    return QColor::fromRgbF(c.x, c.y, c.z);
}

QPen round(const QColor &c, qreal width)
{
    return QPen(c, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
}

QColor black(double alpha)
{
    return QColor(0, 0, 0, int(alpha * 255));
}

QPainterPath triangle(QPointF a, QPointF b, QPointF c)
{
    QPainterPath p(a);
    p.lineTo(b);
    p.lineTo(c);
    p.closeSubpath();
    return p;
}

QPainterPath bow(QPointF a, QPointF b, QPointF c)
{
    QPainterPath p(a);
    p.quadTo(b, c);
    return p;
}

void oval(QPainter &g, const QBrush &fill, const QPen &pen, qreal x, qreal y, qreal rx, qreal ry)
{
    g.setBrush(fill);
    g.setPen(pen);
    g.drawEllipse(QPointF(x, y), rx, ry);
}

} // namespace

void ball(QPainter &g, QPointF at, qreal r, const QColor &colour, qreal turn)
{
    g.save();
    g.setRenderHint(QPainter::Antialiasing);
    g.translate(at);
    g.rotate(turn);
    g.scale(r / 21, r / 21);
    oval(g, colour, round(black(0.18), 1), 0, 0, 21, 21);
    QPainterPath inside;
    inside.addEllipse(QPointF(0, 0), 21, 21);
    g.setClipPath(inside, Qt::IntersectClip);
    g.strokePath(bow({-6, 20}, {-14, 2}, {-2, -20}), round(black(0.22), 2.2));
    g.strokePath(bow({5, 20}, {-2, 2}, {9, -18}), round(black(0.22), 2.2));
    const QColor light(255, 255, 255, 140);
    g.strokePath(bow({-18, -8}, {2, -18}, {18, -4}), round(light, 2.2));
    g.strokePath(bow({-20, 1}, {2, -11}, {21, 4}), round(light, 2.2));
    g.strokePath(bow({-17, 10}, {2, -2}, {18, 11}), round(light, 2.2));
    g.restore();
}

void bit(QPainter &g, const QString &name, qreal side, qreal f, const cat::Style &s)
{
    g.save();
    g.setRenderHint(QPainter::Antialiasing);
    g.scale(side / 52, side / 52);
    const QColor fur = rgb(s.fur), two = rgb(s.fur2), dark = rgb(s.pupil), shade = black(0.2);
    const QPen rim = round(shade, 1);

    if (name == QLatin1String("pupilSize")) {
        oval(g, rgb(s.eye), round(shade, 1.5), 26, 26, 20, 20);
        oval(g, dark, Qt::NoPen, 26, 26, 3 + 13 * f, 16);
        oval(g, Qt::white, Qt::NoPen, 31, 19, 3.5, 3.5);
    } else if (name == QLatin1String("ears")) {
        const qreal top = 30 - 25 * f;
        for (const qreal x : {14.0, 38.0}) {
            const QPainterPath ear = triangle({x - 9, 42}, {x, top}, {x + 9, 42});
            g.strokePath(ear, round(shade, 6));
            g.fillPath(ear, fur);
            g.strokePath(ear, round(fur, 4));
            g.fillPath(triangle({x - 4, 40}, {x, top + 10}, {x + 4, 40}), rgb(s.inner));
        }
    } else if (name == QLatin1String("edge")) {
        const qreal r = 13 + 4 * f;
        oval(g, Qt::NoBrush, round(black(0.22), 2.5 + 8 * f), 26, 26, r, r);
        oval(g, Qt::NoBrush, round(rgb(s.outline), 1 + 8 * f), 26, 26, r, r);
        oval(g, fur, Qt::NoPen, 26, 26, 12, 12);
    } else if (name == QLatin1String("size")) {      // a paw
        g.translate(26, 27);
        g.scale(0.45 + 0.6 * f, 0.45 + 0.6 * f);
        const qreal pads[][4] = {{0, 7, 13, 10.5}, {-15, -4, 4.8, 6.5}, {-5.5, -12, 4.8, 6.5}, {5.5, -12, 4.8, 6.5}, {15, -4, 4.8, 6.5}};
        for (const auto &p : pads)
            oval(g, fur, rim, p[0], p[1], p[2], p[3]);
    } else if (name == QLatin1String("coat")) {
        QPainterPath patch;
        patch.addRoundedRect(QRectF(8, 11, 36, 30), 12, 12);
        g.fillPath(patch, fur);
        g.strokePath(patch, rim);
        g.setClipPath(patch, Qt::IntersectClip);
        for (const qreal x : {17.0, 26.0, 35.0})
            g.strokePath(bow({x + 3, 9}, {x - 4, 20}, {x + 1, 30}), round(two, 4.5));
    } else {                                            // a bow tie
        const QColor colour = rgb(s.accessoryColor);
        for (const QPainterPath &wing : {triangle({26, 26}, {8, 15}, {8, 37}), triangle({26, 26}, {44, 15}, {44, 37})}) {
            g.strokePath(wing, round(shade, 6));
            g.fillPath(wing, colour);
            g.strokePath(wing, round(colour, 4));
        }
        oval(g, colour, round(black(0.35), 1.5), 26, 26, 6, 6);
    }
    g.restore();
}

} // namespace look

// ---- the slider

namespace {
constexpr int kSteps = 1000;
constexpr qreal kBall = 18;
}

YarnSlider::YarnSlider(double lowest, double highest, QWidget *parent)
    : QAbstractSlider(parent), m_lowest(lowest), m_highest(highest)
{
    setOrientation(Qt::Horizontal);
    setRange(0, kSteps);
    setSingleStep(kSteps / 50);
    setPageStep(kSteps / 10);
    setFixedHeight(40);
    setFocusPolicy(Qt::TabFocus);      // a ring for the keyboard, not after every click
    setCursor(Qt::PointingHandCursor);
    connect(this, &QAbstractSlider::valueChanged, this, [this] {
        update();
        if (!m_filling)
            Q_EMIT moved(number());
    });
}

double YarnSlider::number() const
{
    return m_lowest + (m_highest - m_lowest) * value() / kSteps;
}

void YarnSlider::setNumber(double number)
{
    const int wanted = int(std::lround((number - m_lowest) / (m_highest - m_lowest) * kSteps));
    m_filling = true;
    if (!isSliderDown())
        setValue(wanted);
    m_filling = false;
}

void YarnSlider::put(qreal x)
{
    const qreal run = std::max<qreal>(1, width() - 2 * kBall);
    setValue(int(std::lround(std::clamp((x - m_grab - kBall) / run, 0.0, 1.0) * kSteps)));
}

void YarnSlider::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;
    setSliderDown(true);
    const qreal x = event->position().x(), at = kBall + qreal(value()) / kSteps * (width() - 2 * kBall);
    m_grab = std::abs(x - at) > kBall ? 0 : x - at;     // grabbing the ball does not make it jump
    put(x);
}

void YarnSlider::mouseMoveEvent(QMouseEvent *event)
{
    if (isSliderDown())
        put(event->position().x());
}

void YarnSlider::mouseReleaseEvent(QMouseEvent *)
{
    setSliderDown(false);
}

void YarnSlider::paintEvent(QPaintEvent *)
{
    QPainter g(this);
    g.setRenderHint(QPainter::Antialiasing);
    if (!isEnabled())
        g.setOpacity(0.45);
    const qreal w = width(), h = height(), f = qreal(value()) / kSteps, x = kBall + f * (w - 2 * kBall), y = h / 2 + 7;
    const int n = std::max(1, int(std::lround(x / 20)));
    const qreal s = (x - 4) / n, a = 4.5 * (1 + (1 - f) * 0.5);

    QPen rest(QColor(0xD9, 0xC6, 0xB1), 3, Qt::CustomDashLine, Qt::RoundCap);
    rest.setDashPattern({0.01, 3});
    g.setPen(rest);
    g.drawLine(QPointF(x, y), QPointF(w - 4, y));
    QPainterPath thread(QPointF(4, y));
    for (int i = 0; i < n; i++)
        thread.quadTo(4 + s * (i + 0.5), y + (i % 2 == 0 ? a : -a), 4 + s * (i + 1), y);
    g.strokePath(thread, QPen(look::kAccent, 5.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    QPen twist(QColor(255, 255, 255, 102), 1.8, Qt::CustomDashLine, Qt::FlatCap);
    twist.setDashPattern({1.7, 3.3});
    g.strokePath(thread, twist);
    g.setPen(Qt::NoPen);
    g.setBrush(QColor(0x8B, 0x6A, 0x4A));
    g.drawEllipse(QPointF(4.5, y), 4.5, 4.5);
    look::ball(g, {x, h / 2}, kBall - 1, look::kAccent, x / kBall * 57);
    if (hasFocus()) {
        g.setBrush(Qt::NoBrush);
        g.setPen(QPen(look::kDark, 1.5));
        g.drawEllipse(QPointF(x, h / 2), kBall + 1, kBall + 1);
    }
}

// ---- the switch

YarnSwitch::YarnSwitch(const QString &text, QWidget *parent) : QAbstractButton(parent)
{
    setText(text);
    setCheckable(true);
    setFocusPolicy(Qt::TabFocus);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    m_rolling.setDuration(320);
    m_rolling.setEasingCurve(QEasingCurve::OutBack);
    connect(&m_rolling, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_at = v.toReal();
        update();
    });
}

QSize YarnSwitch::sizeHint() const
{
    QFont bold = font();
    bold.setWeight(QFont::DemiBold);
    return {int(std::ceil(QFontMetricsF(bold).horizontalAdvance(text()))) + 64, 30};
}

void YarnSwitch::checkStateSet()
{
    roll();
}

void YarnSwitch::nextCheckState()
{
    QAbstractButton::nextCheckState();
    roll();
}

void YarnSwitch::roll()
{
    const qreal to = isChecked() ? 1 : 0;
    m_rolling.stop();
    if (!isVisible()) {
        m_at = to;
        update();
        return;
    }
    if (qFuzzyCompare(m_at + 1, to + 1))
        return;
    m_rolling.setStartValue(m_at);
    m_rolling.setEndValue(to);
    m_rolling.start();
}

void YarnSwitch::paintEvent(QPaintEvent *)
{
    QPainter g(this);
    g.setRenderHint(QPainter::Antialiasing);
    if (!isEnabled())
        g.setOpacity(0.45);
    QFont bold = font();
    bold.setWeight(QFont::DemiBold);
    g.setFont(bold);
    g.setPen(look::kDark);
    g.drawText(QRectF(0, 0, width() - 62, height()), Qt::AlignVCenter | Qt::AlignLeft | Qt::TextWordWrap, text());

    g.translate(width() - 54, (height() - 30) / 2.0);
    g.setPen(Qt::NoPen);
    g.setBrush(isChecked() ? look::kAccent : QColor(0xD9, 0xC6, 0xB1));
    g.drawRoundedRect(QRectF(3, 13, 48, 4), 2, 2);
    look::ball(g, {13.5 + 27 * m_at, 15}, 12.5, isChecked() ? look::kAccent : QColor(0xB9, 0xA5, 0x8F), 250 * m_at);
    if (hasFocus()) {
        g.setBrush(Qt::NoBrush);
        g.setPen(QPen(look::kDark, 1.5));
        g.drawEllipse(QPointF(13.5 + 27 * m_at, 15), 14, 14);
    }
}

// ---- tiles and drawn buttons

Tile::Tile(const QString &text, int picture, const QColor &idle, QWidget *parent)
    : QAbstractButton(parent), m_idle(idle), m_side(picture)
{
    setText(text);
    setToolTip(text);
    setCheckable(true);
    setFocusPolicy(Qt::TabFocus);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void Tile::setPicture(const QPixmap &picture)
{
    m_picture = picture;
    update();
}

QSize Tile::sizeHint() const
{
    return {m_side + 18, m_side + 34};
}

void Tile::paintEvent(QPaintEvent *)
{
    QPainter g(this);
    g.setRenderHint(QPainter::Antialiasing);
    g.setRenderHint(QPainter::SmoothPixmapTransform);
    g.setPen(hasFocus() ? QPen(look::kDark, 1.5) : QPen(Qt::NoPen));
    g.setBrush(isChecked() ? look::kAccent : m_idle);
    g.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 11, 11);
    g.drawPixmap(QRectF((width() - m_side) / 2.0, 5, m_side, m_side), m_picture, m_picture.rect());

    QFont small = font();
    small.setPixelSize(11);
    if (isChecked())
        small.setBold(true);
    g.setFont(small);
    g.setPen(isChecked() ? QColor(Qt::white) : look::kDark);
    const QRectF label(2, m_side + 6, width() - 4, height() - m_side - 8);
    const QString shown = QFontMetricsF(small).horizontalAdvance(text()) > label.width() * 2
        ? QFontMetricsF(small).elidedText(text(), Qt::ElideRight, label.width())
        : text();
    g.drawText(label, Qt::AlignHCenter | Qt::AlignVCenter | Qt::TextWordWrap, shown);
}

Drawn::Drawn(QSize size, Painting painting, QWidget *parent)
    : QAbstractButton(parent), m_size(size), m_painting(std::move(painting))
{
    setFocusPolicy(Qt::TabFocus);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void Drawn::paintEvent(QPaintEvent *)
{
    QPainter g(this);
    g.setRenderHint(QPainter::Antialiasing);
    m_painting(g, size(), isChecked());
    if (hasFocus()) {
        g.setBrush(Qt::NoBrush);
        g.setPen(QPen(look::kDark, 1.5));
        g.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 9, 9);
    }
}

// ---- rows

void Rows::resizeEvent(QResizeEvent *)
{
    arrange();
}

bool Rows::event(QEvent *event)
{
    if (event->type() == QEvent::LayoutRequest)
        arrange();
    return QWidget::event(event);
}

void Rows::arrange()
{
    constexpr int gap = 6;
    int y = 0;
    QList<QWidget *> row;
    int used = 0;
    const auto flush = [&] {
        int x = (width() - used + gap) / 2, tallest = 0;
        for (QWidget *w : std::as_const(row)) {
            const QSize s = w->sizeHint();
            w->setGeometry(x, y, s.width(), s.height());
            x += s.width() + gap;
            tallest = std::max(tallest, s.height());
        }
        if (!row.isEmpty())
            y += tallest + gap;
        row.clear();
        used = 0;
    };
    for (QWidget *w : findChildren<QWidget *>(Qt::FindDirectChildrenOnly)) {
        const int wide = w->sizeHint().width() + gap;
        if (used + wide - gap > width() && !row.isEmpty())
            flush();
        row << w;
        used += wide;
    }
    flush();
    if (minimumHeight() != y)
        setMinimumHeight(y);
}
