#pragma once

#include "KWinScript.h"

#include <QList>
#include <QObject>
#include <QPointF>
#include <QRect>
#include <QString>

#include <memory>

// Where the pointer is, whether the window in use fills the screen, and where the panels are. A small script (cursor.js)
// is loaded into KWin and reports back over D-Bus.
class CursorFeed : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "local.catcursor")

public:
    // False, with the reason in `error`, if KWin refuses the script.
    bool start(QString *error);

public Q_SLOTS:
    Q_SCRIPTABLE void Position(const QString &text);    // "x y sentMs", called by cursor.js
    Q_SCRIPTABLE void Fullscreen(bool on);              // only when it changes
    Q_SCRIPTABLE void WorkAreas(const QString &text);   // "x y w h;..." for each screen, when it changes

Q_SIGNALS:
    void moved(QPointF position);
    void fullscreen(bool on);
    void workAreas(const QList<QRect> &areas);

private:
    std::unique_ptr<KWinScript> m_script;
};
