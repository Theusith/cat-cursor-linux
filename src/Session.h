// The cat on the screen, from the moment it is turned on until it is turned off: the windows, what
// it listens to and the swapped arrow. Takes the place of Overlay in windows/Overlay.cs.
#pragma once

#include "Cat.h"
#include "CursorFeed.h"
#include "MouseEars.h"
#include "Pointer.h"
#include "Volume.h"

#include <QHash>
#include <QTimer>

class Overlay;
class QScreen;

class Session : public QObject
{
    Q_OBJECT

public:
    Session(const cat::Style &style, double size, const QString &pointer);
    ~Session() override;

    bool start(QString *error);
    void setStyle(const cat::Style &style) { m_cat.setStyle(style); }

Q_SIGNALS:
    void acted(cat::Act act);       // a move with a sound began

private:
    void cover(QScreen *screen);

    QString m_pointer;
    QHash<QScreen *, Overlay *> m_overlays;
    Cat m_cat;
    CursorFeed m_feed;
    MouseEars m_ears;
    Volume m_volume;
    PointerSwap m_swap;
    QTimer m_settle;        // the arrow changes only once a full-screen program settles
    bool m_full = false;
};
