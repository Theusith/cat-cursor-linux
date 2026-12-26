#include "CursorFeed.h"

#include <QDBusConnection>

bool CursorFeed::start(QString *error)
{
    m_script = std::make_unique<KWinScript>();
    if (!QDBusConnection::sessionBus().registerObject(QStringLiteral("/Cursor"), this, QDBusConnection::ExportScriptableSlots)
        || !m_script->load(QStringLiteral(":/cursor.js"), QStringLiteral("catcursor"))) {
        *error = QStringLiteral("O KWin não carregou o script. O Cat Cursor só funciona no KDE Plasma.");
        return false;
    }
    return true;
}

void CursorFeed::Position(const QString &text)
{
    const QStringList fields = text.split(u' ');
    if (fields.size() == 3)
        Q_EMIT moved(QPointF(fields[0].toDouble(), fields[1].toDouble()));
}

void CursorFeed::Fullscreen(bool on)
{
    Q_EMIT fullscreen(on);
}

void CursorFeed::WorkAreas(const QString &text)
{
    QList<QRect> areas;
    for (const QString &one : text.split(u';', Qt::SkipEmptyParts)) {
        const QStringList f = one.split(u' ');
        if (f.size() == 4)
            areas << QRect(f[0].toInt(), f[1].toInt(), f[2].toInt(), f[3].toInt());
    }
    Q_EMIT workAreas(areas);
}
