#include "Session.h"

#include "Overlay.h"
#include "core/Toys.h"

#include <QGuiApplication>
#include <QScreen>

#include <cstdio>

Session::Session(const cat::Style &style, double size, const QString &pointer) : m_pointer(pointer), m_cat(style, size)
{
    connect(&m_feed, &CursorFeed::moved, &m_cat, &Cat::pointerMoved);
    connect(&m_feed, &CursorFeed::moved, this, [this](QPointF at) {
        m_pointer_at = at;
        if (m_yarn)
            m_yarn->pointerMoved(at);
    });
    connect(&m_feed, &CursorFeed::workAreas, this, [this](const QList<QRect> &areas) {
        m_areas = areas;
        if (m_yarn)
            m_yarn->setAreas(areas);
    });
    connect(&m_activity, &Activity::changed, &m_cat, &Cat::setUserActive);
    connect(&m_ears, &MouseEars::pressed, &m_cat, [this](MouseEars::Button button) { m_cat.pressed(button); });
    connect(&m_ears, &MouseEars::held, &m_cat, &Cat::held);
    connect(&m_ears, &MouseEars::scrolled, &m_cat, &Cat::scrolled);
    connect(&m_volume, &Volume::changed, &m_cat, &Cat::volume);
    connect(&m_cat, &Cat::acted, this, &Session::acted);

    // The cat leaves at once. The arrow follows a moment later, so that going quickly from window
    // to window does not make KDE change themes back and forth.
    m_settle.setSingleShot(true);
    m_settle.setInterval(1000);
    connect(&m_settle, &QTimer::timeout, this, [this] {
        if (m_swap)
            m_swap->set(!m_full);
    });
    connect(&m_feed, &CursorFeed::fullscreen, this, [this](bool on) {
        m_full = on;
        m_cat.setAway(on);
        if (m_yarn)
            m_yarn->setVisible(!on);        // not over a game or a film
        m_settle.start();
    });
}

Session::~Session()
{
    m_yarn.reset();
    qDeleteAll(m_overlays);     // first, so that the cat is gone at once
}

void Session::configure(const Settings &settings)
{
    m_cat.setSize(settings.size / 100);
    m_cat.setOpacity(float(settings.opacity));
    m_cat.setNaps(settings.naps);
    m_cat.setToy(cat::readToy(settings.toy.toStdString()));
    // Without the mouse's clicks a click would look like typing, so then the cat stays.
    m_cat.setHideWhileTyping(settings.hideTyping && m_hasActivity && !m_ears.names().isEmpty());
    if (settings.pointer != m_pointer) {
        m_pointer = settings.pointer;
        if (m_started)
            swapArrow();
    }
}

void Session::swapArrow()
{
    m_swap.reset();                 // puts the user's theme back first
    if (m_pointer == QLatin1String("arrow")) {
        pointer::restore();         // in case a swap was left over
        return;
    }
    m_swap = std::make_unique<PointerSwap>();
    m_swap->start(m_pointer);
    if (m_full)
        m_swap->set(false);
}

void Session::throwYarn()
{
    if (m_full)
        return;
    m_yarn = std::make_unique<Yarn>(m_pointer_at, m_areas);
    // Queued: the ball asks from inside its own mouse event.
    connect(m_yarn.get(), &Yarn::putAway, this, &Session::putYarnAway, Qt::QueuedConnection);
    Q_EMIT yarnChanged();
}

void Session::putYarnAway()
{
    m_yarn.reset();
    Q_EMIT yarnChanged();
}

bool Session::start(QString *error)
{
    for (QScreen *screen : QGuiApplication::screens())
        cover(screen);
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &Session::cover);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, [this](QScreen *screen) { delete m_overlays.take(screen); });

    if (!m_feed.start(error))
        return false;
    swapArrow();
    m_started = true;
    m_hasActivity = m_activity.start(150);
    if (!m_hasActivity)
        std::printf("O compositor não avisa quando o teclado está parado: o gato não vai sumir enquanto você digita.\n");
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
