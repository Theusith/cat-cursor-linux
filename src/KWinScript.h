// A script running inside KWin while this object lives: how to reach what only the compositor
// knows, or is allowed to do.
#pragma once

#include <QString>

class KWinScript
{
public:
    KWinScript() = default;
    KWinScript(const KWinScript &) = delete;
    KWinScript &operator=(const KWinScript &) = delete;
    ~KWinScript();

    // `resource` is a .js inside the program, `name` what KWin calls it. False when KWin refuses.
    bool load(const QString &resource, const QString &name);

private:
    QString m_name, m_file;
    bool m_loaded = false;
};
