// Feeds MouseEars made-up mouse events through pipes and checks what it tells.

#include "MouseEars.h"

#include <QCoreApplication>

#include <cstdio>
#include <fcntl.h>
#include <linux/input.h>
#include <unistd.h>

namespace {

QStringList heard;
int failures = 0;

struct Pipe {
    int ends[2];
    Pipe(MouseEars &ears, const char *id, quint64 rel, bool leftHanded = false)
    {
        if (pipe2(ends, O_NONBLOCK) != 0)
            std::abort();
        ears.listen(QString::fromLatin1(id), ends[0], QString::fromLatin1(id), rel, leftHanded);
    }
    void send(int type, int code, int value) const
    {
        input_event e = {};
        e.type = type;
        e.code = code;
        e.value = value;
        if (write(ends[1], &e, sizeof e) != sizeof e)
            std::abort();
    }
    void key(int code, int value) const { send(EV_KEY, code, value); }
    void rel(int code, int value) const { send(EV_REL, code, value); }
};

void expect(const char *what, const QStringList &wanted)
{
    for (int i = 0; i < 3; ++i)
        QCoreApplication::processEvents();
    if (heard != wanted) {
        ++failures;
        std::printf("FAILED %s\n  wanted: %s\n  heard:  %s\n", what,
                    qPrintable(wanted.join(QStringLiteral(" | "))), qPrintable(heard.join(QStringLiteral(" | "))));
    }
    heard.clear();
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    MouseEars ears;
    QObject::connect(&ears, &MouseEars::pressed, &app, [](MouseEars::Button b) { heard << QStringLiteral("press %1").arg(int(b)); });
    QObject::connect(&ears, &MouseEars::held, &app, [](bool l, bool r, bool m) { heard << QStringLiteral("held %1%2%3").arg(l).arg(r).arg(m); });
    QObject::connect(&ears, &MouseEars::scrolled, &app, [](double n) { heard << QStringLiteral("scroll %1").arg(n); });

    const quint64 wheels = quint64(1) << REL_WHEEL | quint64(1) << REL_HWHEEL;
    const Pipe fine(ears, "fine", wheels | quint64(1) << REL_WHEEL_HI_RES | quint64(1) << REL_HWHEEL_HI_RES);
    const Pipe plain(ears, "plain", wheels);
    const Pipe lefty(ears, "lefty", wheels, true);

    fine.key(BTN_LEFT, 1); fine.key(BTN_LEFT, 0);
    expect("left click", {"held 100", "press 0", "held 000"});
    fine.key(BTN_RIGHT, 1); fine.key(BTN_RIGHT, 0); fine.key(BTN_MIDDLE, 1); fine.key(BTN_MIDDLE, 0);
    expect("right and middle", {"held 010", "press 1", "held 000", "held 001", "press 2", "held 000"});
    fine.key(BTN_SIDE, 1); fine.key(KEY_A, 1); fine.rel(REL_X, 5); fine.send(EV_MSC, MSC_SCAN, 30);
    expect("side buttons, keys and movement are nothing", {});
    fine.rel(REL_WHEEL_HI_RES, 120); fine.rel(REL_WHEEL, 1); fine.rel(REL_WHEEL_HI_RES, -60); fine.rel(REL_HWHEEL_HI_RES, 120); fine.rel(REL_HWHEEL, 1);
    expect("fine wheel counts once", {"scroll 1", "scroll -0.5", "scroll 1"});
    plain.rel(REL_WHEEL, -1); plain.rel(REL_HWHEEL, 2);
    expect("plain wheel", {"scroll -1", "scroll 2"});
    lefty.key(BTN_LEFT, 1); lefty.key(BTN_LEFT, 0);
    expect("left-handed", {"held 010", "press 1", "held 000"});

    fine.key(BTN_LEFT, 1);
    expect("first mouse holds", {"held 100", "press 0"});
    plain.key(BTN_LEFT, 1); plain.key(BTN_LEFT, 0);
    expect("second mouse clicks meanwhile", {"press 0"});
    close(fine.ends[1]);
    expect("unplugged while holding", {"held 000"});

    std::printf(failures ? "%d mouse checks FAILED\n" : "mouse checks passed\n", failures);
    return failures ? 1 : 0;
}
