// Cat Cursor for Linux (KDE Plasma, Wayland). So far: the cat follows the pointer, answers clicks
// and scrolling, and a dot takes the place of the arrow.

#include "Cat.h"
#include "CursorFeed.h"
#include "MouseEars.h"
#include "Overlay.h"
#include "Pointer.h"
#include "Sheet.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QHash>
#include <QScreen>
#include <QSocketNotifier>
#include <QSurfaceFormat>
#include <QTimer>

#include <algorithm>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <sys/signalfd.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    // The second process of PointerSwap. No window, no Wayland connection.
    if (argc == 3 && std::strcmp(argv[1], "--pointer-guard") == 0) {
        QCoreApplication app(argc, argv);
        return pointer::guard(QString::fromLocal8Bit(argv[2]));
    }

    // Ctrl+C and friends are read by the event loop, so the KWin script is always unloaded.
    // Blocked before Qt starts any thread.
    sigset_t stop;
    sigemptyset(&stop);
    sigaddset(&stop, SIGINT);
    sigaddset(&stop, SIGTERM);
    sigaddset(&stop, SIGHUP);
    sigprocmask(SIG_BLOCK, &stop, nullptr);

    QSurfaceFormat format = QSurfaceFormat::defaultFormat();
    format.setRenderableType(QSurfaceFormat::OpenGL);      // cat.frag is desktop GLSL
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setAlphaBufferSize(8);       // see-through
    QSurfaceFormat::setDefaultFormat(format);

    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("catcursor"));
    app.setQuitOnLastWindowClosed(false);

    QStringList ids;
    for (const cat::Style &style : cat::builtinStyles())
        ids << QString::fromStdString(style.id);

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({QStringLiteral("style"), QStringLiteral("Personagem: ") + ids.join(QStringLiteral(", ")),
                      QStringLiteral("id"), ids.first()});
    parser.addOption({QStringLiteral("size"), QStringLiteral("Tamanho, de 36 a 150."), QStringLiteral("n"), QStringLiteral("72")});
    parser.addOption({QStringLiteral("pointer"), QStringLiteral("No lugar da seta: dot (ponto), none (nada) ou arrow (não troca)."),
                      QStringLiteral("tipo"), QStringLiteral("dot")});
    parser.addOption({QStringLiteral("restore-pointer"), QStringLiteral("Só devolve a seta, se ela ficou trocada.")});
    parser.addOption({QStringLiteral("seconds"), QStringLiteral("Fecha sozinho depois deste tempo (0: nunca)."),
                      QStringLiteral("n"), QStringLiteral("0")});
    parser.addOption({QStringLiteral("sheet"), QStringLiteral("Só grava uma imagem com os personagens e movimentos."),
                      QStringLiteral("arquivo.png")});
    parser.process(app);

    if (parser.isSet(QStringLiteral("sheet"))) {
        QString error;
        if (writeSheet(parser.value(QStringLiteral("sheet")), &error))
            return 0;
        std::fprintf(stderr, "%s\n", qPrintable(error));
        return 1;
    }

    if (parser.isSet(QStringLiteral("restore-pointer"))) {
        pointer::restore();
        return 0;
    }

    if (!app.platformName().startsWith(QLatin1String("wayland"))) {
        std::fprintf(stderr, "Precisa de uma sessão Wayland.\n");
        return 1;
    }
    const int styleIndex = ids.indexOf(parser.value(QStringLiteral("style")));
    if (styleIndex < 0) {
        std::fprintf(stderr, "Personagem desconhecido. Opções: %s\n", qPrintable(ids.join(QStringLiteral(", "))));
        return 1;
    }
    const double size = std::clamp(parser.value(QStringLiteral("size")).toDouble(), 36.0, 150.0) / 100;
    const QString arrow = parser.value(QStringLiteral("pointer"));
    if (!QStringList{QStringLiteral("dot"), QStringLiteral("none"), QStringLiteral("arrow")}.contains(arrow)) {
        std::fprintf(stderr, "Use --pointer dot, none ou arrow.\n");
        return 1;
    }
    const int seconds = parser.value(QStringLiteral("seconds")).toInt();

    const int stopFd = signalfd(-1, &stop, SFD_CLOEXEC);
    QSocketNotifier stopped(stopFd, QSocketNotifier::Read);
    QObject::connect(&stopped, &QSocketNotifier::activated, &app, &QGuiApplication::quit);

    int status = 0;
    int frames = 0;
    int clicks = 0;
    double notches = 0;
    QHash<QScreen *, Overlay *> overlays;
    {
        Cat pet(cat::builtinStyles()[styleIndex], size);
        const auto cover = [&](QScreen *screen) {
            auto *overlay = new Overlay(screen);
            QObject::connect(&pet, &Cat::changed, overlay, &Overlay::showCat);
            // Queued, so the next frame is not built from inside the painting of this one.
            QObject::connect(overlay, &QOpenGLWindow::frameSwapped, &pet, [&] { ++frames; pet.frameShown(); }, Qt::QueuedConnection);
            overlays.insert(screen, overlay);
        };
        for (QScreen *screen : app.screens())
            cover(screen);
        QObject::connect(&app, &QGuiApplication::screenAdded, &pet, cover);
        QObject::connect(&app, &QGuiApplication::screenRemoved, &pet, [&](QScreen *screen) { delete overlays.take(screen); });

        CursorFeed feed;
        QObject::connect(&feed, &CursorFeed::moved, &pet, [&](QPointF at) { pet.pointerMoved(at); });

        MouseEars ears;
        PointerSwap swap;
        QObject::connect(&ears, &MouseEars::pressed, &pet, [&](MouseEars::Button button) { ++clicks; pet.pressed(button); });
        QObject::connect(&ears, &MouseEars::held, &pet, &Cat::held);
        QObject::connect(&ears, &MouseEars::scrolled, &pet, [&](double by) { notches += std::abs(by); pet.scrolled(by); });

        QString error;
        if (!feed.start(&error)) {
            std::fprintf(stderr, "%s\n", qPrintable(error));
            status = 1;
        } else {
            if (arrow == QLatin1String("arrow"))
                pointer::restore();
            else
                swap.start(arrow);
            ears.start();
            if (ears.names().isEmpty())
                std::printf("Sem acesso ao mouse: o gato não vai reagir a cliques nem à rolagem.\n");
            else
                std::printf("Ouvindo cliques de: %s\n", qPrintable(ears.names().join(QStringLiteral(", "))));
            if (seconds > 0) {
                QTimer::singleShot(seconds * 1000, &app, &QGuiApplication::quit);
                std::printf("Ligado. Fecha sozinho em %d s (Ctrl+C antes).\n", seconds);
            } else {
                std::printf("Ligado. Ctrl+C para fechar.\n");
            }
            std::fflush(stdout);
            status = app.exec();
        }
    }   // the KWin script is unloaded here

    qDeleteAll(overlays);
    close(stopFd);
    std::printf("Quadros desenhados: %d. Cliques ouvidos: %d. Rolagem: %.0f passos.\n", frames, clicks, notches);
    return status;
}
