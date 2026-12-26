#include "Pointer.h"

#include "Child.h"

#include <QCoreApplication>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QPainter>
#include <QSettings>
#include <QStandardPaths>

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <unistd.h>

namespace {

const QString kOurs = QStringLiteral("catcursor-");

// ~/.icons, because KDE's own tool does not look in ~/.local/share/icons.
QString themeFolder(const QString &name)
{
    return QDir::homePath() + QStringLiteral("/.icons/") + name;
}

// What has to be remembered to put things back, kept on disk in case the computer goes off.
QString stateFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation) + QStringLiteral("/catcursor/pointer.ini");
}

// Runs one of KDE's tools. Gives false when it could not do its job.
bool run(const QString &program, const QStringList &arguments, QString *output = nullptr)
{
    QProcess process;
    cleanSignals(process);
    // So that a user theme installed in ~/.local/share/icons is found when putting it back.
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    if (!environment.contains(QStringLiteral("XCURSOR_PATH")))
        environment.insert(QStringLiteral("XCURSOR_PATH"),
                           QStringLiteral("~/.icons:") + QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
                               + QStringLiteral("/icons:/usr/share/icons:/usr/share/pixmaps"));
    process.setProcessEnvironment(environment);
    if (!output)
        process.setStandardOutputFile(QProcess::nullDevice());
    process.start(program, arguments);
    const bool ok = process.waitForFinished(15000) && process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0;
    if (output)
        *output = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    return ok;
}

// The user's own settings, without KDE's defaults under them. Deleting a key through this full
// path removes it; through the bare name it would write a mark that hides the default.
QString userSettings()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/kcminputrc");
}

QStringList cursorKey(const QString &file)
{
    return {QStringLiteral("--file"), file, QStringLiteral("--group"), QStringLiteral("Mouse"),
            QStringLiteral("--key"), QStringLiteral("cursorTheme")};
}

QString themeInUse()
{
    QString name;
    run(QStringLiteral("kreadconfig6"), cursorKey(QStringLiteral("kcminputrc")) << QStringLiteral("--default") << QStringLiteral("breeze_cursors"), &name);
    return name;
}

// An Xcursor file holding the dot, or nothing, at the sizes screens ask for.
bool writeCursor(const QString &path, bool dot)
{
    static constexpr int sizes[] = {24, 30, 36, 48, 60, 72, 96};
    constexpr quint32 count = std::size(sizes), image = 0xfffd0002;
    QByteArray data;
    QDataStream out(&data, QIODevice::WriteOnly);
    out.setByteOrder(QDataStream::LittleEndian);
    out << quint32(0x72756358) << quint32(16) << quint32(0x10000) << count;       // "Xcur"
    quint32 at = 16 + 12 * count;
    for (int n : sizes) {
        out << image << quint32(n) << at;
        at += 36 + 4 * n * n;
    }
    for (int n : sizes) {
        QImage picture(n, n, QImage::Format_ARGB32_Premultiplied);
        picture.fill(Qt::transparent);
        if (dot) {
            // The same dot as on Windows: white rim, dark middle.
            QPainter painter(&picture);
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setPen(Qt::NoPen);
            const double s = n / 24.0, outer = 4.5 * s, inner = outer - 1.5 * s;
            const QPointF middle(n / 2.0, n / 2.0);
            painter.setBrush(Qt::white);
            painter.drawEllipse(middle, outer, outer);
            painter.setBrush(QColor(64, 64, 64));
            painter.drawEllipse(middle, inner, inner);
        }
        out << quint32(36) << image << quint32(n) << quint32(1)
            << quint32(n) << quint32(n) << quint32(n / 2) << quint32(n / 2) << quint32(0);
        for (int y = 0; y < n; ++y) {
            const auto *line = reinterpret_cast<const quint32 *>(picture.constScanLine(y));
            for (int x = 0; x < n; ++x)
                out << line[x];
        }
    }
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

} // namespace

namespace {

// Remembers the user's theme, writes ours and switches to it.
bool switchTheme(const QString &kind)
{
    QString theirs = themeInUse();
    if (theirs.startsWith(kOurs)) {
        pointer::restore();             // left over from a session that ended badly
        theirs = themeInUse();
    }
    // Still ours: it could not be put back, and what is remembered must not be overwritten.
    if (theirs.isEmpty() || theirs.startsWith(kOurs)) {
        std::fprintf(stderr, "Não consegui trocar a seta; ela continua como estava.\n");
        return false;
    }
    QString chosen;
    run(QStringLiteral("kreadconfig6"), cursorKey(userSettings()), &chosen);

    const QString name = kOurs + kind;
    QDir().mkpath(QFileInfo(stateFile()).path());
    {
        QSettings state(stateFile(), QSettings::IniFormat);
        state.setValue(QStringLiteral("theme"), theirs);
        state.setValue(QStringLiteral("chosen"), !chosen.isEmpty());
    }                                   // written to disk before anything changes
    if (!pointer::writeTheme(themeFolder(name), theirs, kind) || !run(QStringLiteral("plasma-apply-cursortheme"), {name})) {
        std::fprintf(stderr, "Não consegui trocar a seta; ela continua como estava.\n");
        pointer::restore();
        return false;
    }
    return true;
}

} // namespace

namespace pointer {

bool writeTheme(const QString &folder, const QString &inherits, const QString &kind)
{
    QDir(folder).removeRecursively();
    const QString cursors = folder + QStringLiteral("/cursors/");
    if (!QDir().mkpath(cursors))
        return false;
    QFile index(folder + QStringLiteral("/index.theme"));
    const QByteArray text = "[Icon Theme]\nName=Cat Cursor\nInherits=" + inherits.toUtf8() + "\n";
    if (!index.open(QIODevice::WriteOnly) || index.write(text) != text.size())
        return false;

    // The arrow, and the arrow with a spinner, each with the other names programs ask for.
    const QList<QStringList> groups = {
        {QStringLiteral("default"), QStringLiteral("left_ptr"), QStringLiteral("arrow"), QStringLiteral("top_left_arrow")},
        {QStringLiteral("progress"), QStringLiteral("left_ptr_watch"), QStringLiteral("half-busy"),
         QStringLiteral("00000000000000020006000e7e9ffc3f"), QStringLiteral("08e8e1c95fe2fc01f976f1e063a24ccd"),
         QStringLiteral("3ecb610c1bf2410f44200f48c40d3599")},
    };
    for (const QStringList &names : groups) {
        if (!writeCursor(cursors + names.first(), kind == QStringLiteral("dot")))
            return false;
        for (const QString &other : names.mid(1))
            if (!QFile::link(names.first(), cursors + other))
                return false;
    }
    return true;
}

void restore()
{
    const QSettings state(stateFile(), QSettings::IniFormat);
    // If the user picked another theme meanwhile, that choice stays.
    if (themeInUse().startsWith(kOurs)) {
        QString theirs = state.value(QStringLiteral("theme")).toString();
        if (theirs.isEmpty() || theirs.startsWith(kOurs))
            theirs = QStringLiteral("breeze_cursors");     // nothing was remembered: KDE's own
        if (!run(QStringLiteral("plasma-apply-cursortheme"), {theirs})) {
            std::fprintf(stderr, "Não consegui voltar ao tema de cursor \"%s\". Tente: catcursor --restore-pointer\n", qPrintable(theirs));
            return;
        }
        // It came from KDE's defaults, not from a choice of the user: leave no choice behind.
        if (!state.value(QStringLiteral("chosen"), false).toBool())
            run(QStringLiteral("kwriteconfig6"), cursorKey(userSettings()) << QStringLiteral("--delete"));
    }
    QDir(themeFolder(kOurs + QStringLiteral("dot"))).removeRecursively();
    QDir(themeFolder(kOurs + QStringLiteral("none"))).removeRecursively();
    QFile::remove(stateFile());
}

int guard(const QString &kind)
{
    // Ctrl+C and a closed terminal reach this process too, and it must outlive them.
    for (int s : {SIGINT, SIGTERM, SIGHUP})
        std::signal(s, SIG_IGN);
    setsid();

    if (!switchTheme(kind))
        return 1;
    bool swapped = true;
    char bytes[64];
    for (;;) {
        const ssize_t got = read(STDIN_FILENO, bytes, sizeof bytes);
        if (got < 0 && errno == EINTR)
            continue;
        if (got <= 0)
            break;
        // Only the newest command counts.
        bool wanted = swapped;
        for (ssize_t i = 0; i < got; ++i)
            if (bytes[i] == '0' || bytes[i] == '1')
                wanted = bytes[i] == '1';
        if (wanted == swapped)
            continue;
        if (wanted)
            swapped = switchTheme(kind);
        else {
            restore();
            swapped = false;
        }
    }
    restore();
    return 0;
}

} // namespace pointer

void PointerSwap::start(const QString &kind)
{
    m_guard = std::make_unique<QProcess>();
    m_guard->setProcessChannelMode(QProcess::ForwardedChannels);
    m_guard->start(QCoreApplication::applicationFilePath(), {QStringLiteral("--pointer-guard"), kind});
}

void PointerSwap::set(bool swapped)
{
    if (!m_guard || swapped == m_swapped)
        return;
    m_swapped = swapped;
    m_guard->write(swapped ? "1\n" : "0\n");
}

PointerSwap::~PointerSwap()
{
    if (!m_guard)
        return;
    m_guard->closeWriteChannel();
    if (!m_guard->waitForFinished(30000))
        (void)m_guard.release();        // destroying it would kill it before it restores
}
