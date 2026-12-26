#pragma once

#include <QImage>
#include <QList>
#include <QString>

// Draws every character and every move into one picture, without opening a window.
// Used to check the drawing against docs/characters.png and docs/reactions.png.
bool writeSheet(const QString &file, QString *error);

// The head of each built-in character, for the icon by the clock and its menu. Empty if the
// graphics card will not draw off screen.
QList<QImage> headPictures(int px);
