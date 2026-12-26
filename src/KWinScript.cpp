#include "KWinScript.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QFile>
#include <QStandardPaths>
#include <QThread>

namespace {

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

bool KWinScript::load(const QString &resource, const QString &name)
{
    m_name = name;
    m_file = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation) + u'/' + name + QStringLiteral("-kwin.js");
    QFile::remove(m_file);
    if (!QFile::copy(resource, m_file))
        return false;

    scripting(QStringLiteral("unloadScript"), {m_name});        // left over if the app was killed
    QDBusReply<int> number = scripting(QStringLiteral("loadScript"), {m_file, m_name});
    for (int attempt = 0; attempt < 10 && number.isValid() && number.value() < 0; ++attempt) {
        QThread::msleep(100);                                   // KWin unloads a moment later
        number = scripting(QStringLiteral("loadScript"), {m_file, m_name});
    }
    if (!number.isValid() || number.value() < 0)
        return false;
    m_loaded = true;
    kwin(QStringLiteral("/Scripting/Script%1").arg(number.value()), QStringLiteral("org.kde.kwin.Script"), QStringLiteral("run"));
    return true;
}

KWinScript::~KWinScript()
{
    if (m_loaded)
        scripting(QStringLiteral("unloadScript"), {m_name});
    if (!m_file.isEmpty())
        QFile::remove(m_file);
}
