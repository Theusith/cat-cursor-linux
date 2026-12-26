#include "Session.h"

#include "Overlay.h"

#include <QGuiApplication>
#include <QScreen>

#include <cstdio>

Session::Session(const cat::Style &style, double size, const QString &pointer) : m_pointer(pointer), m_cat(style, size)
{
    connect(&m_feed, &CursorFeed::moved, &m_cat, &Cat::pointerMoved);
    connect(&m_ears, &MouseEars::pressed, &m_cat, [this](MouseEars::Button button) { m_cat.pressed(button); });
    connect(&m_ears, &MouseEars::held, &m_cat, &Cat::held);
    connect(&m_ears, &MouseEars::scrolled, &m_cat, &Cat::scrolled);
    connect(&m_volume, &Volume::changed, &m_cat, &Cat::volume);
    connect(&m_cat, &Cat::acted, this, &Session::acted);

    // The cat leaves at once. The arrow follows a moment later, so that going quickly from window
    // to window does not make KDE change themes back and forth.
    m_settle.setSingleShot(true);
    m_settle.setInterval(1000);
    connect(&m_settle, &QTimer::timeout, this, [this] { m_swap.set(!m_full); });
    connect(&m_feed, &CursorFeed::fullscreen, this, [this](bool on) {
        m_full = on;
        m_cat.setAway(on);
        m_settle.start();
    });
}

Session::~Session()
{
    qDeleteAll(m_overlays);     // first, so that the cat is gone at once
}

bool Session::start(QString *error)
{
    for (QScreen *screen : QGuiApplication::screens())
        cover(screen);
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &Session::cover);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, [this](QScreen *screen) { delete m_overlays.take(screen); });

    if (!m_feed.start(error))
        return false;
    if (m_pointer == QLatin1String("arrow"))
        pointer::restore();         // in case a swap was left over
    else
        m_swap.start(m_pointer);
    m_ears.start();
    if (m_ears.names().isEmpty())
        std::printf("Sem acesso ao mouse: o gato não vai reagir a cliques nem à rolagem.\n");
    else
        std::printf("Ouvindo cliques de: %s\n", qPrintable(m_ears.names().join(QStringLiteral(", "))));
    std::fflush(stdout);
    return true;
}

void Session::cover(QScreen *screen)
{
    auto *overlay = new Overlay(screen);
    connect(&m_cat, &Cat::changed, overlay, &Overlay::showCat);
    // Queued, so the next frame is not built from inside the painting of this one.
    connect(overlay, &QOpenGLWindow::frameSwapped, &m_cat, &Cat::frameShown, Qt::QueuedConnection);
    m_overlays.insert(screen, overlay);
}
