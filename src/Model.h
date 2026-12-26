#pragma once

#include "Settings.h"
#include "core/Style.h"

#include <QByteArray>
#include <QObject>
#include <QTimer>

#include <functional>
#include <vector>

// The settings and the characters, built in and the user's own: the one place they are changed, for
// the settings window, the menu and the cat alike. Port of the Model in windows/Model.cs.
class Model : public QObject
{
    Q_OBJECT

public:
    // Asked for on the command line; it wins over the settings until something else is chosen.
    struct Asked {
        QString style, pointer;
        double size = 0;
    };

    explicit Model(const Asked &asked);
    ~Model() override;

    // How a character looks, leaving out what it is called: equal for two that look the same.
    static QByteArray look(const cat::Style &style);

    Settings settings() const;      // as they are in effect
    void change(const std::function<void(Settings &)> &edit);

    cat::Style style() const;                                   // the chosen character
    const std::vector<cat::Style> &own() const { return m_own; }    // the user's, oldest first
    std::vector<cat::Style> all() const;                        // built in, then the user's
    bool isBuiltin(const std::string &id) const;

    void select(const QString &id);
    // Changing a built-in character makes a copy first, so the originals always stay.
    void edit(const std::function<void(cat::Style &)> &change);
    void add(cat::Style style);         // a new one, chosen at once
    void duplicate();
    void surprise();
    void remove();                      // the chosen one, if it is the user's

Q_SIGNALS:
    void settingsChanged();
    void styleChanged();        // the chosen character, or the list of them

private:
    void touchStyle();
    void saveSoon() { m_saving.start(); }
    void save();
    void loadStyles();

    Settings m_settings;
    Asked m_asked;
    std::vector<cat::Style> m_own;
    QTimer m_saving;
    bool m_unsaved = false;
};
