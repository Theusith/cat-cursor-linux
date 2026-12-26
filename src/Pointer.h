// The system arrow gives way to a dot while the cat is out, like SystemPointer in
// windows/Native.cs. Only the arrow and the arrow with a spinner change: everything else is
// inherited from the user's own cursor theme.
#pragma once

#include <QProcess>
#include <QString>

#include <memory>

namespace pointer {

// Writes a cursor theme into folder. kind is "dot" or "none".
bool writeTheme(const QString &folder, const QString &inherits, const QString &kind);

// Puts the user's theme back, if ours is still the one in use.
void restore();

// Body of the helper process: swaps the theme, follows the lines "1" (swapped) and "0" (the user's
// own) on the standard input, and restores when that closes.
int guard(const QString &kind);

} // namespace pointer

// Keeps the arrow swapped while this object lives. A second process does the work, so that the
// user's theme also comes back when this one crashes or is killed.
class PointerSwap
{
public:
    ~PointerSwap();
    void start(const QString &kind);
    void set(bool swapped);     // false while a full-screen program is in front

private:
    std::unique_ptr<QProcess> m_guard;
    bool m_swapped = true;
};
