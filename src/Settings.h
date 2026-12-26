// What the user chose, kept in ~/.config/catcursor/settings.ini.
#pragma once

#include <QString>

struct Settings {
    QString style = QStringLiteral("midnight");
    QString pointer = QStringLiteral("dot");        // dot, none or arrow
    QString toy = QStringLiteral("yarn");           // none, any, yarn, mouse, feather or fish
    double size = 72, opacity = 1, soundVolume = 0.5;
    bool enabled = true, sounds = true, naps = true;
    // One for each sound, under the general `sounds`.
    bool soundTap = true, soundMeow = true, soundPurr = true, soundRoll = true, soundFall = true;
    // Off unless asked for, unlike the original: after one key the cat stays away until the mouse moves.
    bool hideTyping = false;

    static Settings load();
    void save() const;
};

// Starting with the session, by a file in ~/.config/autostart that points at this program.
bool startsAtLogin();
bool setStartsAtLogin(bool on);
