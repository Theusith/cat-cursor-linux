#pragma once

#include <QString>

// Draws every character and every move into one picture, without opening a window.
// Used to check the drawing against docs/characters.png and docs/reactions.png.
bool writeSheet(const QString &file, QString *error);
