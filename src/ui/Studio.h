#pragma once

#include "Model.h"
#include "Still.h"
#include "core/Pose.h"
#include "ui/Widgets.h"

#include <QElapsedTimer>
#include <QHash>
#include <QPixmap>
#include <QTimer>
#include <QWidget>

#include <functional>
#include <vector>

class QHBoxLayout;
class QLabel;
class QPushButton;
class QScrollArea;
class QVBoxLayout;
class Stage;

// The window where you pick, change and make characters, and set how the cat behaves. Port of
// windows/Studio.cs.
class Studio : public QWidget
{
    Q_OBJECT

public:
    Studio(Model &model, Still &still);

    void openTab(int tab);

Q_SIGNALS:
    void played(cat::Act act);      // a move to be heard

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;     // the wheel over the gallery
    void showEvent(QShowEvent *) override;
    void hideEvent(QHideEvent *) override;

private:
    QWidget *buildHeader();
    QWidget *buildPreview();
    QWidget *buildSide();
    QWidget *buildGallery();

    void refresh();                 // brings everything in line with the model
    void play(cat::Act act);
    void tick();

    // ---- the form on the right. It is only rebuilt when different rows are needed, so typing
    // keeps its place.
    void fill();
    void styleForm(const cat::Style &style, int tab);
    void cursorForm();
    void heading(const QString &text);
    QLabel *note(const QString &text);
    void row(const QString &text, QWidget *control);
    void separator();
    void words(const QString &text, std::function<QString(const cat::Style &)> get,
               std::function<void(cat::Style &, const QString &)> put, int longest);
    // Choices as pictures of the character itself.
    void pick(const QString &text, const QStringList &names, std::function<int(const cat::Style &)> get,
              std::function<void(cat::Style &, int)> put);
    void slide(const QString &text, double lowest, double highest, std::function<double()> get,
               std::function<void(double)> put);
    void styleSlide(const QString &text, double lowest, double highest, float cat::Style::*field);
    // Ready-made colours, and a dialog for any other one.
    void tint(const QString &text, std::string cat::Style::*field);
    YarnSwitch *check(const QString &text, std::function<bool()> get, std::function<void(bool)> put);
    void toyTiles();

    QPixmap thumbnail(const cat::Style &style);

    Model &m_model;
    Still &m_still;
    cat::Animator m_anim;
    cat::Act m_act = cat::Act::idle;
    QTimer m_timer;
    QTimer m_sample;                // the meow that shows the volume
    QElapsedTimer m_clock;

    Stage *m_stage = nullptr;
    QHash<int, QPushButton *> m_moves;
    QLabel *m_badge = nullptr;
    YarnSwitch *m_power = nullptr;
    QList<Drawn *> m_tabs;
    int m_tab = 0;
    QScrollArea *m_formScroll = nullptr;
    QWidget *m_form = nullptr;
    QVBoxLayout *m_rows = nullptr;
    std::vector<std::function<void()>> m_updates;
    QString m_built;                // which form is up
    QPushButton *m_delete = nullptr;
    QScrollArea *m_shelf = nullptr;
    QWidget *m_gallery = nullptr;
    QString m_listed;               // what the gallery shows
    QString m_shown;                // what the badge shows
    QHash<QString, QPixmap> m_thumbnails;
    bool m_filling = false;
};
