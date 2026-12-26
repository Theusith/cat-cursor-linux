#include "Settings.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QStandardPaths>

#include <algorithm>

namespace {

QSettings store()
{
    return QSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("catcursor"), QStringLiteral("settings"));
}

QString autostartFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/autostart/catcursor.desktop");
}

// The path as the Exec line of a .desktop file wants it.
QString execLine()
{
    QString path = QCoreApplication::applicationFilePath();
    path.replace(u'\\', QStringLiteral("\\\\\\\\"));
    for (const QChar c : {QChar(u'"'), QChar(u'`'), QChar(u'$')})
        path.replace(c, QStringLiteral("\\\\") + c);
    path.replace(u'%', QStringLiteral("%%"));
    return QStringLiteral("Exec=\"") + path + u'"';
}

} // namespace

Settings Settings::load()
{
    const QSettings file = store();
    Settings s;
    s.style = file.value(QStringLiteral("style"), s.style).toString();
    s.pointer = file.value(QStringLiteral("pointer"), s.pointer).toString();
    s.toy = file.value(QStringLiteral("toy"), s.toy).toString();
    s.size = std::clamp(file.value(QStringLiteral("size"), s.size).toDouble(), 36.0, 150.0);
    s.opacity = std::clamp(file.value(QStringLiteral("opacity"), s.opacity).toDouble(), 0.3, 1.0);
    s.soundVolume = std::clamp(file.value(QStringLiteral("soundVolume"), s.soundVolume).toDouble(), 0.05, 1.0);
    s.naps = file.value(QStringLiteral("naps"), s.naps).toBool();
    s.enabled = file.value(QStringLiteral("enabled"), s.enabled).toBool();
    s.sounds = file.value(QStringLiteral("sounds"), s.sounds).toBool();
    s.soundTap = file.value(QStringLiteral("soundTap"), s.soundTap).toBool();
    s.soundMeow = file.value(QStringLiteral("soundMeow"), s.soundMeow).toBool();
    s.soundPurr = file.value(QStringLiteral("soundPurr"), s.soundPurr).toBool();
    s.soundRoll = file.value(QStringLiteral("soundRoll"), s.soundRoll).toBool();
    s.soundFall = file.value(QStringLiteral("soundFall"), s.soundFall).toBool();
    s.hideTyping = file.value(QStringLiteral("hideTyping"), s.hideTyping).toBool();
    return s;
}

void Settings::save() const
{
    QSettings file = store();
    file.setValue(QStringLiteral("style"), style);
    file.setValue(QStringLiteral("pointer"), pointer);
    file.setValue(QStringLiteral("size"), size);
    file.setValue(QStringLiteral("opacity"), opacity);
    file.setValue(QStringLiteral("soundVolume"), soundVolume);
    file.setValue(QStringLiteral("naps"), naps);
    file.setValue(QStringLiteral("enabled"), enabled);
    file.setValue(QStringLiteral("sounds"), sounds);
    file.setValue(QStringLiteral("soundTap"), soundTap);
    file.setValue(QStringLiteral("soundMeow"), soundMeow);
    file.setValue(QStringLiteral("soundPurr"), soundPurr);
    file.setValue(QStringLiteral("soundRoll"), soundRoll);
    file.setValue(QStringLiteral("soundFall"), soundFall);
    file.setValue(QStringLiteral("toy"), toy);
    file.setValue(QStringLiteral("hideTyping"), hideTyping);
}

bool startsAtLogin()
{
    QFile file(autostartFile());
    return file.open(QIODevice::ReadOnly) && QString::fromUtf8(file.readAll()).split(u'\n').contains(execLine());
}

bool setStartsAtLogin(bool on)
{
    if (!on)
        return !QFile::exists(autostartFile()) || QFile::remove(autostartFile());
    QDir().mkpath(QFileInfo(autostartFile()).path());
    QFile file(autostartFile());
    const QByteArray text = "[Desktop Entry]\nType=Application\nName=Cat Cursor\n"
                            "Comment=Um gato que segue o ponteiro\nIcon=catcursor\n" + execLine().toUtf8() + "\n";
    return file.open(QIODevice::WriteOnly) && file.write(text) == text.size();
}
