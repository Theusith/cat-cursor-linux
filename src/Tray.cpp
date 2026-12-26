#include "Tray.h"

#include "Model.h"

#include <QKeySequence>

Tray::Tray(std::function<QImage(const cat::Style &)> head) : m_head(std::move(head))
{
    m_power = m_menu.addAction(QString(), this, &Tray::toggled);
    m_power->setShortcut(QKeySequence(QStringLiteral("Ctrl+Alt+Shift+C")));     // shown only: KWin listens
    m_menu.addSeparator();

    m_styleMenu = m_menu.addMenu(QStringLiteral("Personagem"));
    m_styleGroup = new QActionGroup(this);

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
    m_menu.addAction(QStringLiteral("Personalizar…"), this, &Tray::customizeChosen);
    m_menu.addAction(QStringLiteral("Sair do Cat Cursor"), this, &Tray::quitChosen);

    // The settings window can change this too.
    connect(&m_menu, &QMenu::aboutToShow, this, [this] { m_login->setChecked(startsAtLogin()); });
    m_icon.setContextMenu(&m_menu);
    m_icon.setToolTip(QStringLiteral("Cat Cursor"));
    connect(&m_icon, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger)
            Q_EMIT customizeChosen();
    });
}

void Tray::listStyles(const std::vector<cat::Style> &styles)
{
    QByteArray listed;
    for (const cat::Style &style : styles)
        listed += QByteArray::fromStdString(style.id + "\n" + style.name) + Model::look(style);
    if (listed == m_listed)
        return;
    m_listed = listed;
    m_styleMenu->clear();           // deletes the old entries
    m_styles.clear();
    QHash<QByteArray, QIcon> heads;
    for (const cat::Style &style : styles) {
        const QString id = QString::fromStdString(style.id);
        const QByteArray look = Model::look(style);
        QIcon icon = m_heads.value(look);
        if (icon.isNull())
            icon = QIcon(QPixmap::fromImage(m_head(style)));
        heads.insert(look, icon);
        QString name = QString::fromStdString(style.name);
        name.replace(u'&', QStringLiteral("&&"));       // a & would mark a shortcut letter
        QAction *action = m_styleMenu->addAction(icon, name, this, [this, id] { Q_EMIT styleChosen(id); });
        action->setCheckable(true);
        m_styleGroup->addAction(action);
        m_styles.insert(id, action);
    }
    m_heads = heads;
}

void Tray::show(const Settings &settings, const std::vector<cat::Style> &styles, bool on, bool yarn)
{
    listStyles(styles);
    m_yarn->setText(yarn ? QStringLiteral("Guardar o novelo") : QStringLiteral("Jogar um novelo"));
    m_yarn->setEnabled(on);
    m_hideTyping->setChecked(settings.hideTyping);
    if (QAction *toy = m_toys.value(settings.toy, m_toys.value(QStringLiteral("yarn"))))
        toy->setChecked(true);
    m_power->setText(on ? QStringLiteral("Desligar o gato") : QStringLiteral("Ligar o gato"));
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
