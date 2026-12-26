#include "Tray.h"

#include "core/Style.h"

#include <QActionGroup>
#include <QKeySequence>

Tray::Tray(const QList<QImage> &heads)
{
    m_power = m_menu.addAction(QString(), this, &Tray::toggled);
    m_power->setShortcut(QKeySequence(QStringLiteral("Ctrl+Alt+Shift+C")));     // shown only: KWin listens
    m_menu.addSeparator();

    QMenu *styles = m_menu.addMenu(QStringLiteral("Personagem"));
    auto *group = new QActionGroup(this);
    int i = 0;
    for (const cat::Style &style : cat::builtinStyles()) {
        const QString id = QString::fromStdString(style.id);
        QAction *action = styles->addAction(QString::fromStdString(style.name), this, [this, id] { Q_EMIT styleChosen(id); });
        action->setCheckable(true);
        group->addAction(action);
        if (i < heads.size())
            action->setIcon(QIcon(QPixmap::fromImage(heads[i])));
        m_styles.insert(id, action);
        ++i;
    }

    QMenu *toys = m_menu.addMenu(QStringLiteral("Brinquedo de quando você sai"));
    auto *toyGroup = new QActionGroup(this);
    const std::pair<const char *, const char *> names[] = {
        {"yarn", "Novelo de lã"}, {"mouse", "Ratinho de corda"}, {"feather", "Pena"},
        {"fish", "Peixe de pelúcia"}, {"any", "Surpresa"}, {"none", "Nenhum"},
    };
    for (const auto &[key, label] : names) {
        const QString name = QString::fromLatin1(key);
        QAction *action = toys->addAction(QString::fromUtf8(label), this, [this, name] { Q_EMIT toyChosen(name); });
        action->setCheckable(true);
        toyGroup->addAction(action);
        m_toys.insert(name, action);
    }
    m_yarn = m_menu.addAction(QString(), this, &Tray::yarnChosen);
    m_menu.addSeparator();

    m_sounds = m_menu.addAction(QStringLiteral("Efeitos sonoros"));
    m_sounds->setCheckable(true);
    connect(m_sounds, &QAction::triggered, this, &Tray::soundsChosen);
    m_hideTyping = m_menu.addAction(QStringLiteral("Esconder enquanto você digita"));
    m_hideTyping->setCheckable(true);
    connect(m_hideTyping, &QAction::triggered, this, &Tray::hideTypingChosen);
    m_login = m_menu.addAction(QStringLiteral("Iniciar com o sistema"));
    m_login->setCheckable(true);
    connect(m_login, &QAction::triggered, this, &Tray::loginChosen);
    m_menu.addSeparator();
    m_menu.addAction(QStringLiteral("Sair do Cat Cursor"), this, &Tray::quitChosen);

    m_icon.setContextMenu(&m_menu);
    m_icon.setToolTip(QStringLiteral("Cat Cursor"));
    connect(&m_icon, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger)
            Q_EMIT toggled();
    });
}

void Tray::show(const Settings &settings, bool yarn)
{
    m_yarn->setText(yarn ? QStringLiteral("Guardar o novelo") : QStringLiteral("Jogar um novelo"));
    m_yarn->setEnabled(settings.enabled);
    m_hideTyping->setChecked(settings.hideTyping);
    if (QAction *toy = m_toys.value(settings.toy, m_toys.value(QStringLiteral("yarn"))))
        toy->setChecked(true);
    m_power->setText(settings.enabled ? QStringLiteral("Desligar o gato") : QStringLiteral("Ligar o gato"));
    m_sounds->setChecked(settings.sounds);
    m_login->setChecked(startsAtLogin());
    if (QAction *chosen = m_styles.value(settings.style)) {
        chosen->setChecked(true);
        m_icon.setIcon(chosen->icon());     // the icon follows the character
    }
    m_icon.show();
}

void Tray::say(const QString &message)
{
    m_icon.showMessage(QStringLiteral("Cat Cursor"), message);
}
