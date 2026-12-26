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

    m_sounds = m_menu.addAction(QStringLiteral("Efeitos sonoros"));
    m_sounds->setCheckable(true);
    connect(m_sounds, &QAction::triggered, this, &Tray::soundsChosen);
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

void Tray::show(const Settings &settings)
{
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
