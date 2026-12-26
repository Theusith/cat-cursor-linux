// The cat on the screen, from the moment it is turned on until it is turned off: the windows, what
// it listens to, the swapped arrow and the ball of yarn. Takes the place of Overlay in windows/Overlay.cs.
#pragma once

#include "Activity.h"
#include "Cat.h"
#include "CursorFeed.h"
#include "MouseEars.h"
#include "Pointer.h"
#include "Settings.h"
#include "Volume.h"
#include "Yarn.h"

#include <QHash>
#include <QTimer>

#include <memory>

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
    void configure(const Settings &settings);      // everything but the character
    void throwYarn();
    void putYarnAway();
    bool hasYarn() const { return m_yarn != nullptr; }

Q_SIGNALS:
    void acted(cat::Act act);       // a move with a sound began
    void yarnChanged();             // thrown or put away

private:
    void cover(QScreen *screen);
    void swapArrow();

    QString m_pointer;
    QHash<QScreen *, Overlay *> m_overlays;
    Cat m_cat;
    CursorFeed m_feed;
    MouseEars m_ears;
    Volume m_volume;
    Activity m_activity;
    bool m_hasActivity = false;
    std::unique_ptr<Yarn> m_yarn;
    QPointF m_pointer_at;
    QList<QRect> m_areas;
    std::unique_ptr<PointerSwap> m_swap;
    bool m_started = false;
    QTimer m_settle;        // the arrow changes only once a full-screen program settles
    bool m_full = false;
};
