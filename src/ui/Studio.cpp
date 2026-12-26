#include "ui/Studio.h"

#include "Effects.h"
#include "ToyArt.h"
#include "core/Toys.h"

#include <QColorDialog>
#include <QConicalGradient>
#include <QDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>
#include <QWheelEvent>

#include <algorithm>
#include <tuple>

namespace {

constexpr int kStageWidth = 436, kStageHeight = 326, kCatHeight = 400;

QString text(const char *utf8)
{
    return QString::fromUtf8(utf8);
}

// Only the widgets inside the window: dialogs keep the look of the desktop.
const char *const kSheet = R"(
QWidget#root { background: #EDC5C3; }
QLabel { color: #111111; background: transparent; }
QPushButton#pill { background: #FBF1E6; color: #111111; border: none; border-radius: 14px; padding: 0 13px;
                   min-height: 28px; max-height: 28px; font-size: 12.5px; }
QPushButton#pill:hover { background: #FFFFFF; }
QPushButton#pill:checked { background: #C23A54; color: #FFFFFF; }
QPushButton#pill:focus { text-decoration: underline; }
QFrame#card { background: #FBF1E6; border-radius: 16px; }
QScrollArea, QScrollArea > QWidget > QWidget { background: transparent; border: none; }
QLineEdit { background: #FFFFFF; color: #111111; border: 1px solid rgba(0,0,0,51); border-radius: 10px; padding: 0 7px;
            min-height: 30px; selection-background-color: #C23A54; selection-color: #FFFFFF; }
QScrollBar:vertical { background: #FBF1E6; width: 10px; margin: 0; }
QScrollBar:horizontal { background: #EDC5C3; height: 10px; margin: 0; }
QScrollBar::handle { background: rgba(0,0,0,51); border-radius: 3px; margin: 2px; min-height: 30px; min-width: 30px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; border: none; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }
)";

QPushButton *pill(const QString &label)
{
    auto *button = new QPushButton(label);
    button->setObjectName(QStringLiteral("pill"));
    button->setCursor(Qt::PointingHandCursor);
    button->setFocusPolicy(Qt::TabFocus);
    return button;
}

QColor rgb(const std::string &hex)
{
    return QColor(QLatin1Char('#') + QString::fromStdString(hex));
}

// What to play to show the volume: the meow, or else one of the sounds left on.
cat::Act sample(const Settings &s)
{
    return s.soundMeow ? cat::Act::meow : s.soundTap ? cat::Act::leftPaw : s.soundPurr ? cat::Act::purr
         : s.soundRoll ? cat::Act::roll : cat::Act::fall;
}

// A toy for its tile, as Toys.Picture in windows/Toys.cs.
QPixmap toyPicture(cat::Plaything toy, int px)
{
    QPixmap picture(px, px);
    picture.fill(Qt::transparent);
    QPainter g(&picture);
    g.setRenderHint(QPainter::Antialiasing);
    g.translate(0, px);
    g.scale(px / 38.0, -px / 38.0);
    using cat::Plaything;
    if (toy == Plaything::any) {
        const Plaything real[] = {Plaything::yarn, Plaything::mouse, Plaything::feather, Plaything::fish};
        for (int i = 0; i < 4; i++) {
            g.save();
            g.translate(i % 2 == 0 ? 10.3 : 27.7, i < 2 ? 28 : 9.5);
            g.scale(0.52, 0.52);
            if (real[i] == Plaything::feather)
                g.translate(0, 9);
            toyart::paint(g, real[i], 0.1f, look::kAccent);
            g.restore();
        }
    } else if (toy == Plaything::none) {
        g.setPen(QPen(QColor(0, 0, 0, 90), 1.7, Qt::SolidLine, Qt::RoundCap));
        g.drawEllipse(QRectF(9.9, 9.9, 18.2, 18.2));
        g.drawLine(QPointF(12.6, 12.6), QPointF(25.4, 25.4));
    } else {
        g.translate(19 + (toy == Plaything::mouse ? 3 : 0), 19 + (toy == Plaything::feather ? 9 : toy == Plaything::mouse ? -3 : 0));
        g.scale(1.05, 1.05);
        toyart::paint(g, toy, 0.1f, look::kAccent);
    }
    return picture;
}

} // namespace

// The big preview. Dragging it turns the character.
class Stage : public QWidget
{
public:
    explicit Stage(cat::Animator &anim) : m_anim(anim)
    {
        setFixedSize(kStageWidth, kStageHeight);
        setCursor(Qt::SizeHorCursor);
    }

    void setPicture(const QImage &picture)
    {
        m_picture = picture;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter g(this);
        g.setRenderHint(QPainter::Antialiasing);
        g.setRenderHint(QPainter::SmoothPixmapTransform);
        g.setPen(Qt::NoPen);
        g.setBrush(QColor(0, 0, 0, 14));
        g.drawEllipse(QRectF(68, 174, 300, 126));
        g.drawImage(QRectF(0, -57, kStageWidth, kCatHeight), m_picture);
    }
    void mousePressEvent(QMouseEvent *event) override { m_grab = event->position().x(); }
    void mouseMoveEvent(QMouseEvent *event) override
    {
        const qreal x = event->position().x();
        m_anim.heading = cat::wrapAngle(m_anim.heading + float(x - m_grab) * 0.014f);
        m_grab = x;
    }

private:
    cat::Animator &m_anim;
    QImage m_picture;
    qreal m_grab = 0;
};

Studio::Studio(Model &model, Still &still) : m_model(model), m_still(still)
{
    setWindowTitle(QStringLiteral("Cat Cursor"));
    resize(1010, 780);
    setMinimumSize(910, 700);

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto *root = new QWidget;
    root->setObjectName(QStringLiteral("root"));
    root->setStyleSheet(QString::fromLatin1(kSheet));
    outer->addWidget(root);

    auto *all = new QVBoxLayout(root);
    all->setContentsMargins(20, 14, 20, 10);
    all->setSpacing(6);
    all->addWidget(buildHeader());
    auto *middle = new QHBoxLayout;
    middle->setSpacing(18);
    middle->addWidget(buildPreview(), 1);
    middle->addWidget(buildSide());
    all->addLayout(middle, 1);
    all->addWidget(buildGallery());

    m_sample.setSingleShot(true);
    m_sample.setInterval(200);      // once the slider rests
    connect(&m_sample, &QTimer::timeout, this, [this] { Q_EMIT played(sample(m_model.settings())); });
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.setInterval(16);
    connect(&m_timer, &QTimer::timeout, this, &Studio::tick);
    connect(&m_model, &Model::styleChanged, this, &Studio::refresh);
    connect(&m_model, &Model::settingsChanged, this, &Studio::refresh);

    play(cat::Act::idle);
    refresh();
}

QWidget *Studio::buildHeader()
{
    auto *bar = new QWidget;
    auto *line = new QHBoxLayout(bar);
    line->setContentsMargins(0, 0, 0, 0);
    line->setSpacing(10);
    m_badge = new QLabel;
    m_badge->setFixedSize(36, 36);
    m_badge->setScaledContents(true);
    auto *title = new QLabel(QStringLiteral("Cat Cursor"));
    title->setStyleSheet(QStringLiteral("font-size: 17px; font-weight: bold;"));
    m_power = new YarnSwitch(QStringLiteral("Desligado"));
    connect(m_power, &QAbstractButton::clicked, this, [this](bool on) {
        m_model.change([on](Settings &s) { s.enabled = on; });
    });
    line->addWidget(m_badge);
    line->addWidget(title);
    line->addStretch();
    line->addWidget(m_power);
    return bar;
}

QWidget *Studio::buildPreview()
{
    auto *column = new QWidget;
    auto *down = new QVBoxLayout(column);
    down->setContentsMargins(0, 8, 0, 0);
    m_stage = new Stage(m_anim);
    down->addWidget(m_stage, 0, Qt::AlignHCenter);
    auto *hint = new QLabel(text("Arraste para girar"));
    hint->setStyleSheet(QStringLiteral("color: #7B4349; font-size: 11.5px;"));
    down->addWidget(hint, 0, Qt::AlignRight);

    auto *moves = new Rows;
    const std::pair<cat::Act, const char *> names[] = {
        {cat::Act::idle, "Parado"}, {cat::Act::walk, "Andar"}, {cat::Act::run, "Correr"}, {cat::Act::sit, "Sentar"},
        {cat::Act::loading, "Carregando"}, {cat::Act::sleep, "Dormir"}, {cat::Act::wake, "Acordar"},
        {cat::Act::leftPaw, "Pata esquerda"}, {cat::Act::rightPaw, "Pata direita"}, {cat::Act::bothPaws, "Duas patas"},
        {cat::Act::drag, "Arrastar"}, {cat::Act::fall, "Girar e cair"}, {cat::Act::purr, "Ronronar"},
        {cat::Act::stretch, "Espreguiçar"}, {cat::Act::meow, "Falar"}, {cat::Act::roll, "Enrolar"}, {cat::Act::play, "Brincar"},
    };
    for (const auto &[act, name] : names) {
        QPushButton *button = pill(text(name));
        button->setCheckable(true);
        button->setParent(moves);
        const cat::Act chosen = act;
        connect(button, &QPushButton::clicked, this, [this, chosen] {
            play(chosen);
            Q_EMIT played(chosen);
        });
        m_moves.insert(int(act), button);
    }
    down->addWidget(moves);
    down->addStretch();
    return column;
}

QWidget *Studio::buildSide()
{
    auto *column = new QWidget;
    column->setFixedWidth(340);
    auto *down = new QVBoxLayout(column);
    down->setContentsMargins(0, 0, 0, 0);
    down->setSpacing(8);

    auto *tabs = new QHBoxLayout;
    tabs->setSpacing(6);
    const std::pair<const char *, const char *> names[] = {
        {"coat", "Pelagem"}, {"pupilSize", "Rosto"}, {"ears", "Forma"}, {"extras", "Extras"}, {"edge", "Adesivo"}, {"size", "Cursor"},
    };
    int i = 0;
    for (const auto &[icon, name] : names) {
        const QString which = QString::fromLatin1(icon);
        auto *tab = new Drawn({51, 44}, [this, which](QPainter &g, QSize size, bool on) {
            g.setPen(Qt::NoPen);
            g.setBrush(on ? look::kAccent : look::kCard);
            g.drawRoundedRect(QRectF(0, 0, size.width(), size.height()), 14, 14);
            g.translate((size.width() - 34) / 2.0, (size.height() - 34) / 2.0);
            look::bit(g, which, 34, 0.62, m_model.style());
        });
        tab->setCheckable(true);
        tab->setToolTip(text(name));
        tab->setAccessibleName(text(name));
        const int n = i++;
        connect(tab, &QAbstractButton::clicked, this, [this, n] { openTab(n); });
        m_tabs << tab;
        tabs->addWidget(tab);
    }
    down->addLayout(tabs);

    auto *card = new QFrame;
    card->setObjectName(QStringLiteral("card"));
    auto *inside = new QVBoxLayout(card);
    inside->setContentsMargins(0, 4, 2, 4);
    m_formScroll = new QScrollArea;
    m_formScroll->setWidgetResizable(true);
    m_formScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_form = new QWidget;
    m_rows = new QVBoxLayout(m_form);
    m_rows->setContentsMargins(14, 10, 10, 12);
    m_rows->setSpacing(6);
    m_formScroll->setWidget(m_form);
    m_form->setAutoFillBackground(false);      // setWidget turns it on
    m_formScroll->viewport()->setAutoFillBackground(false);
    inside->addWidget(m_formScroll);
    down->addWidget(card, 1);
    return column;
}

QWidget *Studio::buildGallery()
{
    auto *foot = new QWidget;
    auto *down = new QVBoxLayout(foot);
    down->setContentsMargins(0, 0, 0, 0);

    auto *bar = new QHBoxLayout;
    auto *title = new QLabel(QStringLiteral("Estilos"));
    title->setStyleSheet(QStringLiteral("font-weight: bold;"));
    bar->addWidget(title);
    bar->addStretch();
    m_delete = pill(QStringLiteral("Excluir"));
    QPushButton *copy = pill(QStringLiteral("Copiar este estilo")), *surprise = pill(QStringLiteral("Me surpreenda"));
    connect(m_delete, &QPushButton::clicked, this, [this] {
        const QString name = QString::fromStdString(m_model.style().name);
        // Not a QMessageBox: that one can leave Enter on the button that destroys.
        QDialog question(this);
        question.setWindowTitle(QStringLiteral("Excluir estilo"));
        auto *down = new QVBoxLayout(&question);
        down->addWidget(new QLabel(text("Excluir “%1”? Não dá para recuperar depois.").arg(name)));
        auto *buttons = new QHBoxLayout;
        auto *yes = new QPushButton(QStringLiteral("Excluir")), *no = new QPushButton(QStringLiteral("Cancelar"));
        yes->setAutoDefault(false);
        no->setDefault(true);
        connect(yes, &QPushButton::clicked, &question, &QDialog::accept);
        connect(no, &QPushButton::clicked, &question, &QDialog::reject);
        buttons->addStretch();
        buttons->addWidget(yes);
        buttons->addWidget(no);
        down->addLayout(buttons);
        no->setFocus();
        if (question.exec() == QDialog::Accepted)
            m_model.remove();
    });
    connect(copy, &QPushButton::clicked, this, [this] { m_model.duplicate(); });
    connect(surprise, &QPushButton::clicked, this, [this] { m_model.surprise(); });
    bar->addWidget(m_delete);
    bar->addWidget(copy);
    bar->addWidget(surprise);
    down->addLayout(bar);

    m_shelf = new QScrollArea;
    m_shelf->setWidgetResizable(true);
    m_shelf->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_shelf->setFixedHeight(122);
    m_gallery = new QWidget;
    auto *row = new QHBoxLayout(m_gallery);
    row->setContentsMargins(0, 2, 0, 4);
    row->setSpacing(8);
    row->setAlignment(Qt::AlignLeft);
    m_shelf->setWidget(m_gallery);
    m_gallery->setAutoFillBackground(false);
    m_shelf->viewport()->setAutoFillBackground(false);
    m_shelf->viewport()->installEventFilter(this);
    down->addWidget(m_shelf);
    return foot;
}

bool Studio::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_shelf->viewport() && event->type() == QEvent::Wheel) {
        const QPoint turned = static_cast<QWheelEvent *>(event)->angleDelta();
        QScrollBar *bar = m_shelf->horizontalScrollBar();
        bar->setValue(bar->value() - (turned.y() != 0 ? turned.y() : turned.x()));
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

void Studio::showEvent(QShowEvent *)
{
    m_clock.start();
    m_timer.start();
    refresh();
}

void Studio::hideEvent(QHideEvent *)
{
    m_timer.stop();
}

void Studio::openTab(int tab)
{
    m_tab = std::clamp(tab, 0, 5);
    fill();
    m_formScroll->verticalScrollBar()->setValue(0);
}

void Studio::play(cat::Act act)
{
    m_act = act;
    if (act == cat::Act::play)
        m_anim.toys = cat::readToy(m_model.settings().toy.toStdString());
    m_anim.play(act, true);
    for (auto it = m_moves.begin(); it != m_moves.end(); ++it)
        it.value()->setChecked(it.key() == int(act));
}

void Studio::tick()
{
    if (isMinimized())
        return;
    const float dt = std::clamp(float(m_clock.restart()) / 1000, 0.001f, 0.05f);
    m_anim.gait = m_act == cat::Act::run ? 2.7f : 1.5f;
    m_anim.step(dt);
    if (cat::duration(m_act) && m_anim.finished())
        play(cat::Act::idle);
    const float scale = float(kStageWidth / 240.0 * devicePixelRatioF());
    m_stage->setPicture(m_still.live(m_anim, m_model.style(), scale));
}

QPixmap Studio::thumbnail(const cat::Style &style)
{
    const QString key = QString::fromUtf8(Model::look(style));
    if (const auto it = m_thumbnails.constFind(key); it != m_thumbnails.constEnd())
        return *it;
    if (m_thumbnails.size() > 150)
        m_thumbnails.clear();
    Still::Shot shot;
    shot.heading = -2.2f;
    shot.crop = QRectF(52, 38, 142, 142);
    const QPixmap picture = QPixmap::fromImage(m_still.image(style, shot, 144 / 142.0f + 0.0001f));
    m_thumbnails.insert(key, picture);
    return picture;
}

void Studio::refresh()
{
    const Settings settings = m_model.settings();
    const cat::Style style = m_model.style();
    m_power->setChecked(settings.enabled);
    m_power->setText(settings.enabled ? QStringLiteral("Ligado") : QStringLiteral("Desligado"));
    m_delete->setVisible(!m_model.isBuiltin(style.id));

    const QString face = QString::fromUtf8(Model::look(style));
    if (face != m_shown) {
        m_shown = face;
        const QImage badge = m_still.badge(style, 72);
        m_badge->setPixmap(QPixmap::fromImage(badge));
        setWindowIcon(QIcon(QPixmap::fromImage(badge)));
        for (Drawn *tab : std::as_const(m_tabs))
            tab->update();
    }

    // The user's own come first, the newest at the front.
    std::vector<cat::Style> list(m_model.own().rbegin(), m_model.own().rend());
    list.insert(list.end(), cat::builtinStyles().begin(), cat::builtinStyles().end());
    QString listed = QString::fromStdString(style.id);
    for (const cat::Style &s : list)
        listed += QString::fromStdString(s.id + "\n" + s.name) + QString::fromUtf8(Model::look(s));
    if (listed != m_listed) {
        m_listed = listed;
        QLayout *row = m_gallery->layout();
        while (QLayoutItem *item = row->takeAt(0)) {
            if (QWidget *w = item->widget()) {
                w->hide();
                w->deleteLater();       // it may be the one that was just clicked
            }
            delete item;
        }
        QWidget *chosen = nullptr;
        for (const cat::Style &s : list) {
            auto *tile = new Tile(QString::fromStdString(s.name), 68, look::kCard);
            tile->setPicture(thumbnail(s));
            tile->setChecked(s.id == style.id);
            const QString id = QString::fromStdString(s.id);
            connect(tile, &QAbstractButton::clicked, this, [this, id] {
                m_listed.clear();       // a click on the chosen one unchecks it
                m_model.select(id);
            });
            row->addWidget(tile);
            if (s.id == style.id)
                chosen = tile;
        }
        if (chosen) {
            QTimer::singleShot(0, this, [this, chosen = QPointer<QWidget>(chosen)] {
                if (chosen)
                    m_shelf->ensureWidgetVisible(chosen, 8, 0);
            });
        }
    }
    fill();
}

// ---- the form

void Studio::fill()
{
    const cat::Style style = m_model.style();
    for (int i = 0; i < m_tabs.size(); i++)
        m_tabs[i]->setChecked(i == m_tab);
    const QString need = m_tab == 5 ? QStringLiteral("cursor")
                                    : QStringLiteral("%1 %2 %3 %4").arg(m_tab).arg(int(style.animal))
                                          .arg(style.pattern == cat::Pattern::solid).arg(style.accessory == cat::Accessory::none);
    if (need != m_built) {
        m_built = need;
        m_updates.clear();
        while (QLayoutItem *item = m_rows->takeAt(0)) {
            if (QWidget *w = item->widget()) {
                w->hide();
                w->deleteLater();
            }
            delete item;
        }
        const char *titles[] = {"Pelagem", "Rosto", "Forma", "Extras", "Adesivo", "Cursor"};
        QLabel *title = note(text(titles[m_tab]));
        title->setStyleSheet(QStringLiteral("font-size: 15px; font-weight: bold;"));
        if (m_tab == 5)
            cursorForm();
        else
            styleForm(style, m_tab);
        m_rows->addStretch();
    }
    m_filling = true;
    for (const auto &update : m_updates)
        update();
    m_filling = false;
}

void Studio::heading(const QString &label)
{
    auto *l = new QLabel(label);
    l->setStyleSheet(QStringLiteral("font-weight: bold; margin-top: 6px;"));
    m_rows->addWidget(l);
}

QLabel *Studio::note(const QString &label)
{
    auto *l = new QLabel(label);
    l->setWordWrap(true);
    l->setStyleSheet(QStringLiteral("color: #7B4349; font-size: 12px;"));
    m_rows->addWidget(l);
    return l;
}

void Studio::row(const QString &label, QWidget *control)
{
    auto *l = new QLabel(label);
    l->setStyleSheet(QStringLiteral("font-size: 12.5px; font-weight: 600; margin-top: 4px;"));
    control->setAccessibleName(label);
    m_rows->addWidget(l);
    m_rows->addWidget(control);
}

void Studio::separator()
{
    auto *line = new QWidget;
    line->setFixedHeight(1);
    line->setAttribute(Qt::WA_StyledBackground);
    line->setStyleSheet(QStringLiteral("background: rgba(0,0,0,26);"));
    m_rows->addSpacing(2);
    m_rows->addWidget(line);
}

void Studio::words(const QString &label, std::function<QString(const cat::Style &)> get,
                   std::function<void(cat::Style &, const QString &)> put, int longest)
{
    auto *box = new QLineEdit;
    box->setMaxLength(longest);
    connect(box, &QLineEdit::textEdited, this, [this, put](const QString &typed) {
        m_model.edit([&](cat::Style &s) { put(s, typed); });
    });
    m_updates.push_back([this, box, get] {
        const QString value = get(m_model.style());
        if (box->text() != value)      // not while typing: the cursor would jump to the end
            box->setText(value);
    });
    row(label, box);
}

void Studio::pick(const QString &label, const QStringList &names, std::function<int(const cat::Style &)> get,
                  std::function<void(cat::Style &, int)> put)
{
    auto *grid = new QWidget;
    auto *cells = new QGridLayout(grid);
    cells->setContentsMargins(0, 0, 0, 0);
    cells->setSpacing(6);
    cells->setAlignment(Qt::AlignLeft);
    QList<Tile *> tiles;
    for (int i = 0; i < names.size(); i++) {
        auto *tile = new Tile(names[i], 50, Qt::white);
        tile->setAccessibleName(label + QStringLiteral(": ") + names[i]);
        connect(tile, &QAbstractButton::clicked, this, [this, put, i] {
            m_model.edit([&](cat::Style &s) { put(s, i); });
            fill();
        });
        cells->addWidget(tile, i / 4, i % 4);
        tiles << tile;
    }
    m_updates.push_back([this, tiles, get, put] {
        const cat::Style style = m_model.style();
        for (int i = 0; i < tiles.size(); i++) {
            cat::Style variant = style;
            put(variant, i);
            tiles[i]->setPicture(thumbnail(variant));
            tiles[i]->setChecked(get(style) == i);
        }
    });
    row(label, grid);
}

void Studio::slide(const QString &label, double lowest, double highest, std::function<double()> get,
                   std::function<void(double)> put)
{
    auto *slider = new YarnSlider(lowest, highest);
    connect(slider, &YarnSlider::moved, this, [put](double v) { put(v); });
    m_updates.push_back([slider, get] {
        slider->setNumber(get());
        slider->update();
    });
    row(label, slider);
}

void Studio::styleSlide(const QString &label, double lowest, double highest, float cat::Style::*field)
{
    slide(
        label, lowest, highest, [this, field] { return double(m_model.style().*field); },
        [this, field](double v) { m_model.edit([&](cat::Style &s) { s.*field = float(v); }); });
}

void Studio::tint(const QString &label, std::string cat::Style::*field)
{
    auto *line = new QWidget;
    auto *cells = new QHBoxLayout(line);
    cells->setContentsMargins(0, 0, 0, 0);
    cells->setSpacing(2);
    cells->setAlignment(Qt::AlignLeft);
    QList<Drawn *> buttons;

    auto *any = new Drawn({27, 27}, [this, field](QPainter &g, QSize, bool) {
        QConicalGradient hues(13.5, 13.5, 90);
        for (int i = 0; i <= 6; i++)
            hues.setColorAt(i / 6.0, QColor::fromHsv((360 - i * 60) % 360, 255, 255));
        g.setPen(Qt::NoPen);
        g.setBrush(hues);
        g.drawEllipse(QPointF(13.5, 13.5), 13.5, 13.5);
        g.setPen(QPen(Qt::white, 1.5));
        g.setBrush(rgb(m_model.style().*field));
        g.drawEllipse(QPointF(13.5, 13.5), 8.5, 8.5);
    });
    any->setToolTip(QStringLiteral("Qualquer outra cor"));
    any->setAccessibleName(label + QStringLiteral(": qualquer outra cor"));
    connect(any, &QAbstractButton::clicked, this, [this, field, label] {
        const QColor c = QColorDialog::getColor(rgb(m_model.style().*field), this, label);
        if (!c.isValid())
            return;
        const std::string hex = c.name().mid(1).toUpper().toStdString();
        m_model.edit([&](cat::Style &s) { s.*field = hex; });
    });
    cells->addWidget(any);
    buttons << any;

    for (const char *paint : {"050505", "FFFFFF", "8A5A3C", "F08A2C", "F3CB57", "D8382E", "F2A0B5", "8E4FD0", "3E86D0"}) {
        const std::string hex = paint;
        auto *dot = new Drawn({27, 27}, [this, field, hex](QPainter &g, QSize, bool) {
            look::ball(g, {13.5, 13.5}, 11, rgb(hex), 0);
            if (QString::fromStdString(m_model.style().*field).compare(QString::fromStdString(hex), Qt::CaseInsensitive) == 0) {
                g.setBrush(Qt::NoBrush);
                g.setPen(QPen(look::kDark, 2));
                g.drawEllipse(QPointF(13.5, 13.5), 12.5, 12.5);
            }
        });
        dot->setAccessibleName(label + QStringLiteral(" #") + QString::fromStdString(hex));
        connect(dot, &QAbstractButton::clicked, this, [this, field, hex] {
            m_model.edit([&](cat::Style &s) { s.*field = hex; });
        });
        cells->addWidget(dot);
        buttons << dot;
    }
    m_updates.push_back([buttons] {
        for (Drawn *b : buttons)
            b->update();
    });
    row(label, line);
}

YarnSwitch *Studio::check(const QString &label, std::function<bool()> get, std::function<void(bool)> put)
{
    auto *box = new YarnSwitch(label);
    connect(box, &QAbstractButton::clicked, this, [this, put](bool on) {
        put(on);
        fill();
    });
    m_updates.push_back([box, get] { box->setChecked(get()); });
    m_rows->addWidget(box);
    return box;
}

void Studio::styleForm(const cat::Style &style, int tab)
{
    using cat::Style;
    if (tab == 0) {
        words(
            QStringLiteral("Nome"), [](const Style &s) { return QString::fromStdString(s.name); },
            [](Style &s, const QString &v) { s.name = v.toStdString(); }, 40);
        QLabel *copies = note(text("Mude qualquer coisa para começar a sua própria cópia."));
        m_updates.push_back([this, copies] { copies->setVisible(m_model.isBuiltin(m_model.style().id)); });
        pick(
            QStringLiteral("Personagem"), {text("Gato"), text("Raposa"), text("Coelho"), text("Urso"), text("Cachorro")},
            [](const Style &s) { return int(s.animal); },
            [](Style &s, int i) {
                const char *says[] = {"MEOW!", "YIP!", "SQUEAK!", "ROAR!", "WOOF!", "HEY!"};
                const auto animal = cat::Animal(i);
                if (s.word == says[int(s.animal)])
                    s.word = says[i];
                if (animal == cat::Animal::fox)
                    s.fluff = 2.4f;
                else if (s.animal == cat::Animal::fox)
                    s.fluff = 1;
                s.animal = animal;
            });
        pick(
            text("Padrão"), {text("Liso"), text("Listras"), text("Smoking"), text("Manchas"), text("Pontas escuras"), text("Pintas")},
            [](const Style &s) { return int(s.pattern); }, [](Style &s, int i) { s.pattern = cat::Pattern(i); });
        tint(text("Cor principal"), &Style::fur);
        if (style.pattern != cat::Pattern::solid || style.animal == cat::Animal::bear)
            tint(text("Segunda cor"), &Style::fur2);
        tint(text("Dentro das orelhas"), &Style::inner);
    } else if (tab == 1) {
        styleSlide(text("Tamanho dos olhos"), 0.6, 1.4, &Style::eyeSize);
        styleSlide(text("Tamanho das pupilas"), 0.3, 0.95, &Style::pupilSize);
        tint(text("Olhos"), &Style::eye);
        tint(text("Pupilas"), &Style::pupil);
        if (style.animal == cat::Animal::cat || style.animal == cat::Animal::bunny || style.animal == cat::Animal::bear) {
            check(
                text("Focinho"), [this] { return m_model.style().nose; },
                [this](bool v) { m_model.edit([v](Style &s) { s.nose = v; }); });
        }
    } else if (tab == 2) {
        styleSlide(text("Corpo"), 0.8, 1.35, &Style::chub);
        styleSlide(text("Cabeça"), 0.8, 1.25, &Style::head);
        styleSlide(text("Orelhas"), 0.5, 1.5, &Style::ears);
        styleSlide(text("Rabo"), 0.4, 1.3, &Style::tail);
        if (style.animal != cat::Animal::bunny && style.animal != cat::Animal::bear)
            styleSlide(text("Pelo do rabo"), 0.8, 3, &Style::fluff);
    } else if (tab == 3) {
        pick(
            text("Usando"), {text("Nada"), text("Coleira com guizo"), text("Laço"), text("Gorro de Natal")},
            [](const Style &s) { return int(s.accessory); }, [](Style &s, int i) { s.accessory = cat::Accessory(i); });
        if (style.accessory != cat::Accessory::none)
            tint(text("Cor do acessório"), &Style::accessoryColor);
    } else {
        styleSlide(text("Largura da borda"), 0, 2, &Style::outlineWidth);
        tint(text("Cor da borda"), &Style::outline);
        words(
            QStringLiteral("Fala"), [](const Style &s) { return effects::says(s.word); },
            [](Style &s, const QString &v) {
                if (v != effects::says(s.word))
                    s.word = v.toStdString();
            },
            10);
        tint(text("Corações e estrelas"), &Style::accent);
    }
}

void Studio::toyTiles()
{
    auto *grid = new QWidget;
    auto *cells = new QGridLayout(grid);
    cells->setContentsMargins(0, 0, 0, 0);
    cells->setSpacing(6);
    cells->setAlignment(Qt::AlignLeft);
    const std::pair<const char *, const char *> toys[] = {
        {"none", "Nenhum"}, {"any", "Surpresa"}, {"yarn", "Novelo de lã"},
        {"mouse", "Ratinho de corda"}, {"feather", "Pena"}, {"fish", "Peixe de pelúcia"},
    };
    QList<std::pair<QString, Tile *>> tiles;
    int i = 0;
    for (const auto &[key, label] : toys) {
        const QString name = QString::fromLatin1(key);
        const cat::Plaything toy = cat::readToy(key);
        auto *tile = new Tile(text(label), 46, Qt::white);
        tile->setFixedWidth(94);
        tile->setPicture(toyPicture(toy, 92));
        connect(tile, &QAbstractButton::clicked, this, [this, name, toy] {
            m_model.change([&](Settings &s) { s.toy = name; });
            if (toy != cat::Plaything::none)
                play(cat::Act::play);       // show it at once
            fill();
        });
        cells->addWidget(tile, i / 3, i % 3);
        tiles << std::pair{name, tile};
        i++;
    }
    m_updates.push_back([this, tiles] {
        const cat::Plaything chosen = cat::readToy(m_model.settings().toy.toStdString());
        for (const auto &[name, tile] : tiles)
            tile->setChecked(cat::readToy(name.toStdString()) == chosen);
    });
    row(text("Quando você sai, ele brinca com"), grid);
    note(text("Depois de alguns segundos parado. Para assim que você mexe o mouse ou digita."));
}

void Studio::cursorForm()
{
    const auto percent = [this](double Settings::*field) {
        return std::pair<std::function<double()>, std::function<void(double)>>{
            [this, field] { return m_model.settings().*field; },
            [this, field](double v) { m_model.change([&](Settings &s) { s.*field = v; }); }};
    };
    const auto flag = [this](const char *label, bool Settings::*field) {
        return check(
            text(label), [this, field] { return m_model.settings().*field; },
            [this, field](bool v) { m_model.change([&](Settings &s) { s.*field = v; }); });
    };

    const auto size = percent(&Settings::size), opacity = percent(&Settings::opacity);
    slide(QStringLiteral("Tamanho"), 36, 150, size.first, size.second);
    slide(QStringLiteral("Opacidade"), 0.3, 1, opacity.first, opacity.second);
    separator();
    toyTiles();
    separator();
    check(
        text("Esconder a seta normal"), [this] { return m_model.settings().pointer != QLatin1String("arrow"); },
        [this](bool v) {
            m_model.change([v](Settings &s) { s.pointer = v ? QStringLiteral("dot") : QStringLiteral("arrow"); });
        });
    YarnSwitch *dot = check(
        text("Mostrar um ponto onde você clica"), [this] { return m_model.settings().pointer != QLatin1String("none"); },
        [this](bool v) {
            m_model.change([v](Settings &s) { s.pointer = v ? QStringLiteral("dot") : QStringLiteral("none"); });
        });
    m_updates.push_back([this, dot] { dot->setEnabled(m_model.settings().pointer != QLatin1String("arrow")); });
    flag("Sair da frente enquanto você digita", &Settings::hideTyping);
    flag("Cochilar quando você sai", &Settings::naps);
    separator();
    check(
        text("Efeitos sonoros"), [this] { return m_model.settings().sounds; },
        [this](bool v) {
            m_model.change([v](Settings &s) { s.sounds = v; });
            if (v)
                Q_EMIT played(sample(m_model.settings()));
        });
    slide(
        QStringLiteral("Volume"), 0.05, 1, [this] { return m_model.settings().soundVolume; },
        [this](double v) {
            m_model.change([v](Settings &s) { s.soundVolume = v; });
            m_sample.start();
        });
    QWidget *volume = m_rows->itemAt(m_rows->count() - 1)->widget();
    m_updates.push_back([this, volume] { volume->setEnabled(m_model.settings().sounds); });
    const std::tuple<const char *, bool Settings::*, cat::Act> each[] = {
        {"Som dos cliques", &Settings::soundTap, cat::Act::leftPaw},
        {"Miado ao mudar o volume", &Settings::soundMeow, cat::Act::meow},
        {"Ronrom ao sacudir de leve", &Settings::soundPurr, cat::Act::purr},
        {"Som da rolagem", &Settings::soundRoll, cat::Act::roll},
        {"Som da queda ao sacudir forte", &Settings::soundFall, cat::Act::fall},
    };
    for (const auto &[label, field, act] : each) {
        YarnSwitch *one = check(
            text(label), [this, field] { return m_model.settings().*field; },
            [this, field, act](bool v) {
                m_model.change([&](Settings &s) { s.*field = v; });
                if (v)
                    Q_EMIT played(act);     // hear what was switched on
            });
        m_updates.push_back([this, one] { one->setEnabled(m_model.settings().sounds); });
    }
    separator();
    check(
        text("Abrir quando você entrar no sistema"), [] { return startsAtLogin(); },
        [this](bool v) {
            if (!setStartsAtLogin(v))
                QMessageBox::warning(this, QStringLiteral("Cat Cursor"), text("Não consegui mudar o início automático."));
        });
    separator();
    heading(text("O que ele faz"));
    note(text("Clique: bate com a pata\nArrastar: puxa com as duas patas\nRolagem: se enrola\nVolume: fala\n"
              "Sacudir de leve: ronrona\nSacudir forte: fica tonto\nParado: senta, brinca e depois dorme"));
    note(text("Ctrl + Alt + Shift + C liga e desliga o gato de qualquer lugar."));
}
