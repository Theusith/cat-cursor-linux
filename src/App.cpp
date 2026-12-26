#include "App.h"

#include "Sheet.h"
#include "core/Toys.h"

#include <QCoreApplication>
#include <QDBusConnection>

#include <cstdio>

App::App(const Asked &asked) : m_asked(asked), m_settings(Settings::load()), m_tray(headPictures(64))
{
    connect(&m_tray, &Tray::toggled, this, &App::Toggle);
    connect(&m_tray, &Tray::quitChosen, qApp, &QCoreApplication::quit);
    connect(&m_tray, &Tray::styleChosen, this, [this](const QString &id) {
        m_asked.style.clear();
        m_settings.style = id;
        m_settings.save();
        if (m_session)
            m_session->setStyle(style());
        refresh();
    });
    connect(&m_tray, &Tray::soundsChosen, this, [this](bool on) {
        m_settings.sounds = on;
        m_settings.save();
        if (on)
            m_sounds.play(cat::Act::meow, style().animal);
        refresh();
    });
    connect(&m_tray, &Tray::toyChosen, this, [this](const QString &name) {
        m_settings.toy = name;
        m_settings.save();
        if (m_session)
            m_session->setToy(cat::readToy(name.toStdString()));
        refresh();
    });
    connect(&m_tray, &Tray::yarnChosen, this, [this] {
        if (!m_session)
            return;
        if (m_session->hasYarn())
            m_session->putYarnAway();
        else
            m_session->throwYarn();
    });
    connect(&m_tray, &Tray::hideTypingChosen, this, [this](bool on) {
        m_settings.hideTyping = on;
        m_settings.save();
        if (m_session)
            m_session->setHideWhileTyping(on);
        refresh();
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
    if (m_settings.enabled && !turnOn(error))
        return false;
    refresh();
    return true;
}

void App::Toggle()
{
    if (m_session) {
        m_session.reset();
        m_settings.enabled = false;
    } else {
        QString error;
        if (!turnOn(&error)) {
            m_tray.say(error);
            std::fprintf(stderr, "%s\n", qPrintable(error));
            refresh();
            return;
        }
        m_settings.enabled = true;
    }
    m_settings.save();
    refresh();
}

bool App::turnOn(QString *error)
{
    const Settings settings = now();
    auto session = std::make_unique<Session>(style(), settings.size / 100, settings.pointer);
    connect(session.get(), &Session::acted, this, [this](cat::Act act) {
        if (m_settings.sounds)
            m_sounds.play(act, style().animal);
    });
    connect(session.get(), &Session::yarnChanged, this, &App::refresh);
    session->setToy(cat::readToy(settings.toy.toStdString()));
    if (!session->start(error))
        return false;
    session->setHideWhileTyping(settings.hideTyping);
    m_session = std::move(session);
    return true;
}

Settings App::now() const
{
    Settings s = m_settings;
    if (!m_asked.style.isEmpty())
        s.style = m_asked.style;
    if (!m_asked.pointer.isEmpty())
        s.pointer = m_asked.pointer;
    if (m_asked.size > 0)
        s.size = m_asked.size;
    s.enabled = m_session != nullptr;
    return s;
}

const cat::Style &App::style() const
{
    const std::string id = now().style.toStdString();
    for (const cat::Style &style : cat::builtinStyles())
        if (style.id == id)
            return style;
    return cat::builtinStyles().front();
}
