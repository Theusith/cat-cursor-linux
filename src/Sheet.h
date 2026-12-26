#pragma once

#include <QString>

// Draws every character and every move into one picture, without opening a window.
// Used to check the drawing against docs/characters.png and docs/reactions.png.
bool writeSheet(const QString &file, QString *error);

// Draws the program's icon in the usual sizes into an icon theme folder such as
// ~/.local/share/icons/hicolor. For installing.
bool writeIcons(const QString &theme, QString *error);
