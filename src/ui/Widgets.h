// The look of the settings window: its colours, its small drawings and its controls. Port of the
// "yarn" look in windows/Play.cs.
#pragma once

#include "core/Style.h"

#include <QAbstractButton>
#include <QAbstractSlider>
#include <QColor>
#include <QPixmap>
#include <QString>
#include <QVariantAnimation>

#include <functional>

namespace look {

inline const QColor kAccent(0xC2, 0x3A, 0x54);      // what is chosen
inline const QColor kCard(0xFB, 0xF1, 0xE6);
inline const QColor kPage(0xED, 0xC5, 0xC3);        // behind the cards
inline const QColor kSoft(0x7B, 0x43, 0x49);        // quiet text
inline const QColor kDark(0x11, 0x11, 0x11);

// A ball of yarn of radius r, turned by so many degrees.
void ball(QPainter &g, QPointF at, qreal r, const QColor &colour, qreal turn);

// The drawings on the tabs, on a square of `side`: coat, pupilSize, ears, extras, edge or size.
void bit(QPainter &g, const QString &name, qreal side, qreal f, const cat::Style &style);

} // namespace look

// A slider drawn as a ball of yarn rolling along its thread. The mouse and the keys work as with
// any slider.
class YarnSlider : public QAbstractSlider
{
    Q_OBJECT

public:
    YarnSlider(double lowest, double highest, QWidget *parent = nullptr);

    double number() const;
    void setNumber(double number);      // without saying it changed

Q_SIGNALS:
    void moved(double number);          // by the user

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void put(qreal x);

    double m_lowest, m_highest;
    qreal m_grab = 0;
    bool m_filling = false;
};

// A switch: the ball rolls along its strand.
class YarnSwitch : public QAbstractButton
{
    Q_OBJECT

public:
    explicit YarnSwitch(const QString &text, QWidget *parent = nullptr);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *) override;
    void checkStateSet() override;
    void nextCheckState() override;

private:
    void roll();

    QVariantAnimation m_rolling;
    qreal m_at = 0;     // 0 off, 1 on
};

// A choice shown as a picture with its name under it.
class Tile : public QAbstractButton
{
    Q_OBJECT

public:
    Tile(const QString &text, int picture, const QColor &idle, QWidget *parent = nullptr);

    void setPicture(const QPixmap &picture);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QPixmap m_picture;
    QColor m_idle;
    int m_side;
};

// A button drawn by whoever makes it: the tabs and the colours.
class Drawn : public QAbstractButton
{
    Q_OBJECT

public:
    using Painting = std::function<void(QPainter &, QSize, bool checked)>;
    Drawn(QSize size, Painting painting, QWidget *parent = nullptr);

    QSize sizeHint() const override { return m_size; }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QSize m_size;
    Painting m_painting;
};

// Children in rows that wrap, each row centred.
class Rows : public QWidget
{
    Q_OBJECT

public:
    using QWidget::QWidget;

protected:
    void resizeEvent(QResizeEvent *) override;
    bool event(QEvent *event) override;

private:
    void arrange();
};
