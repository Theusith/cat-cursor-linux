// Cat Cursor for Linux (KDE Plasma, Wayland). A cat that follows the pointer, answers clicks and
// scrolling, and gets out of the way of full-screen programs.

#include "App.h"
#include "Model.h"
#include "Pointer.h"
#include "Sheet.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QLoggingCategory>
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

    QApplication app(argc, argv);       // widgets for the menu of the icon by the clock
    app.setApplicationName(QStringLiteral("catcursor"));
    app.setApplicationDisplayName(QStringLiteral("Cat Cursor"));
    app.setDesktopFileName(QStringLiteral("catcursor"));       // the windows belong to the menu entry
    app.setQuitOnLastWindowClosed(false);
    QLoggingCategory::setFilterRules(QStringLiteral("qt.multimedia.ffmpeg.info=false"));      // a greeting in the terminal

    QStringList ids;
    for (const cat::Style &style : cat::builtinStyles())
        ids << QString::fromStdString(style.id);

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({QStringLiteral("style"), QStringLiteral("Personagem: ") + ids.join(QStringLiteral(", ")), QStringLiteral("id")});
    parser.addOption({QStringLiteral("size"), QStringLiteral("Tamanho, de 36 a 150."), QStringLiteral("n")});
    parser.addOption({QStringLiteral("pointer"), QStringLiteral("No lugar da seta: dot (ponto), none (nada) ou arrow (não troca)."),
                      QStringLiteral("tipo")});
    parser.addOption({QStringLiteral("restore-pointer"), QStringLiteral("Só devolve a seta, se ela ficou trocada.")});
    parser.addOption({QStringLiteral("seconds"), QStringLiteral("Fecha sozinho depois deste tempo (0: nunca)."),
                      QStringLiteral("n"), QStringLiteral("0")});
    parser.addOption({QStringLiteral("settings"), QStringLiteral("Abre a janela de configurações.")});
    parser.addOption({QStringLiteral("sheet"), QStringLiteral("Só grava uma imagem com os personagens e movimentos."),
                      QStringLiteral("arquivo.png")});
    parser.addOption({QStringLiteral("icons"), QStringLiteral("Só grava o ícone do programa nesta pasta de ícones (para instalar)."),
                      QStringLiteral("pasta")});
    parser.process(app);

    if (parser.isSet(QStringLiteral("icons"))) {
        QString error;
        if (!writeIcons(parser.value(QStringLiteral("icons")), &error)) {
            std::fprintf(stderr, "%s\n", qPrintable(error));
            return 1;
        }
        return 0;
    }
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
    Model::Asked asked;
    if (parser.isSet(QStringLiteral("style"))) {
        asked.style = parser.value(QStringLiteral("style"));
        if (!ids.contains(asked.style)) {
            std::fprintf(stderr, "Personagem desconhecido. Opções: %s\n", qPrintable(ids.join(QStringLiteral(", "))));
            return 1;
        }
    }
    if (parser.isSet(QStringLiteral("size")))
        asked.size = std::clamp(parser.value(QStringLiteral("size")).toDouble(), 36.0, 150.0);
    if (parser.isSet(QStringLiteral("pointer"))) {
        asked.pointer = parser.value(QStringLiteral("pointer"));
        if (!QStringList{QStringLiteral("dot"), QStringLiteral("none"), QStringLiteral("arrow")}.contains(asked.pointer)) {
            std::fprintf(stderr, "Use --pointer dot, none ou arrow.\n");
            return 1;
        }
    }
    const int seconds = parser.value(QStringLiteral("seconds")).toInt();

    if (!QDBusConnection::sessionBus().registerService(QStringLiteral("local.catcursor"))) {
        // Started again: show the window of the one that is running.
        const QDBusMessage show = QDBusMessage::createMethodCall(QStringLiteral("local.catcursor"), QStringLiteral("/App"),
                                                                 QStringLiteral("local.catcursor"), QStringLiteral("ShowSettings"));
        const bool shown = QDBusConnection::sessionBus().call(show).type() == QDBusMessage::ReplyMessage;
        std::fprintf(stderr, shown ? "O Cat Cursor já está rodando: abri a janela dele.\n"
                                   : "O Cat Cursor já está rodando: o ícone fica perto do relógio.\n");
        return shown ? 0 : 1;
    }

    const int stopFd = signalfd(-1, &stop, SFD_CLOEXEC);
    QSocketNotifier stopped(stopFd, QSocketNotifier::Read);
    QObject::connect(&stopped, &QSocketNotifier::activated, &app, &QCoreApplication::quit);

    int status = 0;
    {
        App pet(asked);
        QString error;
        if (!pet.start(&error)) {
            std::fprintf(stderr, "%s\n", qPrintable(error));
            status = 1;
        } else {
            if (parser.isSet(QStringLiteral("settings")))
                pet.ShowSettings();
            if (seconds > 0) {
                QTimer::singleShot(seconds * 1000, &app, &QCoreApplication::quit);
                std::printf("Fecha sozinho em %d s (Ctrl+C antes).\n", seconds);
            } else {
                std::printf("Rodando. Feche pelo ícone perto do relógio, ou com Ctrl+C.\n");
            }
            std::fflush(stdout);
            status = app.exec();
        }
    }   // the arrow and the KWin scripts are put back here
    close(stopFd);
    return status;
}
