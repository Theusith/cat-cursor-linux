// Programs started by this one must not inherit the signals it blocks or ignores.
#pragma once

#include <QProcess>

#include <csignal>
#include <sys/prctl.h>

// With dieWithUs, the program is also told to stop when this one goes, however it goes.
inline void cleanSignals(QProcess &process, bool dieWithUs = false)
{
    process.setChildProcessModifier([dieWithUs] {
        sigset_t none;
        sigemptyset(&none);
        sigprocmask(SIG_SETMASK, &none, nullptr);
        for (int s : {SIGINT, SIGTERM, SIGHUP})
            std::signal(s, SIG_DFL);
        if (dieWithUs)
            prctl(PR_SET_PDEATHSIG, SIGTERM);
    });
}
