#pragma once

#include <QObject>
#include <QPointF>
#include <QString>

// Where the pointer is. A small script (cursor.js) is loaded into KWin and reports back over D-Bus.
class CursorFeed : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "local.catcursor")

public:
    ~CursorFeed() override;

    // False, with the reason in `error`, if the app already runs or KWin refuses the script.
    bool start(QString *error);

public Q_SLOTS:
    Q_SCRIPTABLE void Position(const QString &text);     // "x y sentMs", called by cursor.js

Q_SIGNALS:
    void moved(QPointF position, qint64 sentMs);

private:
    QString m_script;       // the copy of cursor.js that KWin reads
    bool m_loaded = false;
};
