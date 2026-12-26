#include "CursorFeed.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QFile>
#include <QStandardPaths>
#include <QThread>

namespace {

const QString kName = QStringLiteral("local.catcursor");
const QString kPlugin = QStringLiteral("catcursor");

QDBusMessage kwin(const QString &path, const QString &interface, const QString &method, const QVariantList &args = {})
{
    auto message = QDBusMessage::createMethodCall(QStringLiteral("org.kde.KWin"), path, interface, method);
    message.setArguments(args);
    return QDBusConnection::sessionBus().call(message);
}

QDBusMessage scripting(const QString &method, const QVariantList &args)
{
    return kwin(QStringLiteral("/Scripting"), QStringLiteral("org.kde.kwin.Scripting"), method, args);
}

} // namespace

bool CursorFeed::start(QString *error)
{
    auto bus = QDBusConnection::sessionBus();
    if (!bus.registerObject(QStringLiteral("/Cursor"), this, QDBusConnection::ExportScriptableSlots)
        || !bus.registerService(kName)) {
        *error = QStringLiteral("O Cat Cursor já está rodando.");
        return false;
    }

    m_script = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation) + QStringLiteral("/catcursor-kwin.js");
    QFile::remove(m_script);
    if (!QFile::copy(QStringLiteral(":/cursor.js"), m_script)) {
        *error = QStringLiteral("Não foi possível gravar ") + m_script;
        return false;
    }

    scripting(QStringLiteral("unloadScript"), {kPlugin});       // left over if the app was killed
    QDBusReply<int> number = scripting(QStringLiteral("loadScript"), {m_script, kPlugin});
    for (int attempt = 0; attempt < 10 && number.isValid() && number.value() < 0; ++attempt) {
        QThread::msleep(100);                                   // KWin unloads a moment later
        number = scripting(QStringLiteral("loadScript"), {m_script, kPlugin});
    }
    if (!number.isValid() || number.value() < 0) {
        *error = QStringLiteral("O KWin não carregou o script. Este protótipo só funciona no KDE Plasma.");
        return false;
    }
    m_loaded = true;
    kwin(QStringLiteral("/Scripting/Script%1").arg(number.value()), QStringLiteral("org.kde.kwin.Script"), QStringLiteral("run"));
    return true;
}

CursorFeed::~CursorFeed()
{
    if (m_loaded)
        scripting(QStringLiteral("unloadScript"), {kPlugin});
    if (!m_script.isEmpty())
        QFile::remove(m_script);
}

void CursorFeed::Position(const QString &text)
{
    const QStringList fields = text.split(u' ');
    if (fields.size() == 3)
        Q_EMIT moved(QPointF(fields[0].toDouble(), fields[1].toDouble()), fields[2].toLongLong());
}
