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
