#include "App.h"

#include "core/Toys.h"

#include <QCoreApplication>
#include <QDBusConnection>

#include <cstdio>

App::App(const Model::Asked &asked)
    : m_model(asked), m_tray([this](const cat::Style &style) { return m_still.head(style, 64); })
{
    QString error;
    if (!m_still.init(&error))
        std::fprintf(stderr, "Sem desenho fora da tela: %s\n", qPrintable(error));

    m_later.setSingleShot(true);
    m_later.setInterval(150);
    connect(&m_later, &QTimer::timeout, this, &App::refresh);

    connect(&m_model, &Model::settingsChanged, this, &App::apply);
    connect(&m_model, &Model::styleChanged, this, [this] {
        if (m_session)
            m_session->setStyle(m_model.style());
        m_later.start();
    });

    connect(&m_tray, &Tray::toggled, this, &App::Toggle);
    connect(&m_tray, &Tray::customizeChosen, this, &App::ShowSettings);
    connect(&m_tray, &Tray::quitChosen, qApp, &QCoreApplication::quit);
    connect(&m_tray, &Tray::styleChosen, &m_model, &Model::select);
    connect(&m_tray, &Tray::toyChosen, this, [this](const QString &name) {
        m_model.change([&](Settings &s) { s.toy = name; });
    });
    connect(&m_tray, &Tray::yarnChosen, this, [this] {
        if (!m_session)
            return;
        if (m_session->hasYarn())
            m_session->putYarnAway();
        else
            m_session->throwYarn();
    });
    connect(&m_tray, &Tray::soundsChosen, this, [this](bool on) {
        m_model.change([on](Settings &s) { s.sounds = on; });
        if (on)
            play(cat::Act::meow);
    });
    connect(&m_tray, &Tray::hideTypingChosen, this, [this](bool on) {
        m_model.change([on](Settings &s) { s.hideTyping = on; });
    });
    connect(&m_tray, &Tray::loginChosen, this, [this](bool on) {
        if (!setStartsAtLogin(on))
            m_tray.say(QStringLiteral("Não consegui mudar o início automático."));
        refresh();
    });
}

bool App::start(QString *error)
{
    if (!QDBusConnection::sessionBus().registerObject(QStringLiteral("/App"), this, QDBusConnection::ExportScriptableSlots)
        || !m_shortcut.load(QStringLiteral(":/keys.js"), QStringLiteral("catcursor-keys")))
        std::fprintf(stderr, "O atalho Ctrl+Alt+Shift+C não pôde ser registrado.\n");
    m_sounds.setVolume(float(m_model.settings().soundVolume));
    if (m_model.settings().enabled && !turnOn(error))
        return false;
    refresh();
    return true;
}

void App::Toggle()
{
    const bool on = !m_session;
    m_model.change([on](Settings &s) { s.enabled = on; });
}

void App::ShowSettings()
{
    if (!m_studio) {
        m_studio = std::make_unique<Studio>(m_model, m_still);
        connect(m_studio.get(), &Studio::played, this, &App::play);
    }
    // Under Wayland a program may not bring its own window forward, but a window that has just
    // appeared gets the focus. So one that is behind others is put up again.
    if (m_studio->isVisible() && !m_studio->isActiveWindow())
        m_studio->hide();
    m_studio->showNormal();
    m_studio->raise();
    m_studio->activateWindow();
}

void App::apply()
{
    const Settings settings = m_model.settings();
    m_sounds.setVolume(float(settings.soundVolume));
    if (!settings.enabled) {
        m_session.reset();
    } else if (!m_session) {
        QString error;
        if (!turnOn(&error)) {
            m_tray.say(error);
            std::fprintf(stderr, "%s\n", qPrintable(error));
            m_model.change([](Settings &s) { s.enabled = false; });     // comes back here, off
            return;
        }
    }
    if (m_session)
        m_session->configure(settings);
    m_later.start();
}

bool App::turnOn(QString *error)
{
    const Settings settings = m_model.settings();
    auto session = std::make_unique<Session>(m_model.style(), settings.size / 100, settings.pointer);
    connect(session.get(), &Session::acted, this, &App::play);
    connect(session.get(), &Session::yarnChanged, this, &App::refresh);
    if (!session->start(error))
        return false;
    session->configure(settings);
    m_session = std::move(session);
    return true;
}

void App::refresh()
{
    m_tray.show(m_model.settings(), m_model.all(), m_session != nullptr, m_session && m_session->hasYarn());
}

void App::play(cat::Act act)
{
    const Settings s = m_model.settings();
    bool wanted = s.sounds;
    switch (act) {
    case cat::Act::leftPaw:
    case cat::Act::rightPaw:
    case cat::Act::bothPaws: wanted = wanted && s.soundTap; break;
    case cat::Act::meow: wanted = wanted && s.soundMeow; break;
    case cat::Act::purr: wanted = wanted && s.soundPurr; break;
    case cat::Act::roll: wanted = wanted && s.soundRoll; break;
    case cat::Act::fall: wanted = wanted && s.soundFall; break;
    default: break;
    }
    if (wanted)
        m_sounds.play(act, m_model.style().animal);
}
