/*
 * ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   KD's Homebrew Linux Distro
 * ---------------------------------
 * kdos-boxes: the Boxes application.
 *
 * ONE WINDOW, AND WORK THAT OUTLIVES IT. Making a box and installing in one
 * take minutes. A window closed meanwhile is hidden, the program stays until
 * the work has ended, says so in a notification and then goes. A second start
 * shows the same window again.
 */

#include "boxesapp.h"
#include "boxtool.h"

#include <KAboutData>
#include <KDBusService>
#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <KNotification>

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlExtensionPlugin>
#include <QQuickStyle>
#include <QTimer>
#include <QWindow>

#include <cstdio>

Q_IMPORT_QML_PLUGIN(org_kdos_boxesPlugin)

using namespace Qt::StringLiterals;

namespace
{
/* How long a program with no window stays for its notification's button. */
constexpr int NotificationGraceMs = 10 * 60 * 1000;
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    KLocalizedString::setApplicationDomain("kdos-boxes");

    KAboutData about(u"kdos-boxes"_s, i18nc("@title the application's name", "Boxes"), QStringLiteral(KDOS_BOXES_VERSION), i18n("Make and look after boxes"), KAboutLicense::MIT);
    about.setHomepage(u"https://kdos.dev/"_s);
    about.setOrganizationDomain(QByteArrayLiteral("kdos.io"));
    about.setDesktopFileName(u"io.kdos.boxes"_s);
    KAboutData::setApplicationData(about);
    QApplication::setWindowIcon(QIcon::fromTheme(u"preferences-virtualization-container"_s));

    QCommandLineParser parser;
    about.setupCommandLine(&parser);
    const QCommandLineOption newOption(u"new"_s, i18n("Make a new box"));
    parser.addOption(newOption);
    parser.addPositionalArgument(u"box"_s, i18n("Open this box"), u"[box]"_s);
    parser.process(app);
    about.processCommandLine(&parser);
    /* Before the service below hands the request to a window already open,
     * so a wrong word is answered where it was typed. */
    const QStringList boxes = parser.positionalArguments();
    if (boxes.size() > 1 || (boxes.size() == 1 && !Kdos::BoxTool::isValidBoxName(boxes.first()))) {
        std::fprintf(stderr, "kdos-boxes: '%s' is not a box name\n", qPrintable(boxes.join(u' ')));
        return 2;
    }

    KDBusService service(KDBusService::Unique);

    /* The desktop style, so the controls are the session's own; an explicit
     * QT_QUICK_CONTROLS_STYLE wins. */
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(u"org.kde.desktop"_s);
    }
    /* Main.qml hides or closes its window; what ends the program is
     * leave(). */
    QApplication::setQuitOnLastWindowClosed(false);

    QQmlApplicationEngine engine;
    KLocalization::setupLocalizedContext(&engine);
    auto *state = engine.singletonInstance<Kdos::BoxesApp *>("org.kdos.boxes", "Boxes");
    engine.loadFromModule("org.kdos.boxes", "Main");
    if (engine.rootObjects().isEmpty() || !state) {
        return 1;
    }
    auto *window = qobject_cast<QWindow *>(engine.rootObjects().constFirst());
    if (!window) {
        return 1;
    }

    const auto show = [window] {
        window->show();
        window->raise();
        window->requestActivate();
    };
    const auto request = [state, &newOption](const QCommandLineParser &p) {
        if (p.isSet(newOption)) {
            Q_EMIT state->newRequested();
        } else if (const QStringList names = p.positionalArguments(); !names.isEmpty()) {
            Q_EMIT state->boxRequested(names.constFirst());
        }
    };

    QTimer grace;
    grace.setSingleShot(true);
    grace.setInterval(NotificationGraceMs);
    const auto leave = [window, state, &grace] {
        if (!window->isVisible() && !state->isWorking() && !grace.isActive()) {
            QCoreApplication::quit();
        }
    };
    QObject::connect(&grace, &QTimer::timeout, &app, leave);
    QObject::connect(window, &QWindow::visibleChanged, &app, leave, Qt::QueuedConnection);
    QObject::connect(state, &Kdos::BoxesApp::busyChanged, &app, leave, Qt::QueuedConnection);
    QObject::connect(state->newBox()->job(), &Kdos::CreateJob::stateChanged, &app, leave, Qt::QueuedConnection);

    QObject::connect(state, &Kdos::BoxesApp::workEnded, &app, [&](const QString &event, const QString &title, const QString &text, const QString &box) {
        if (window->isVisible()) {
            return;
        }
        grace.start();
        auto *n = new KNotification(event);
        n->setTitle(title);
        /* Plasma reads markup in a notification, and a box's shown name is
         * any text. */
        n->setText(text.toHtmlEscaped());
        KNotificationAction *open = n->addDefaultAction(i18nc("@action:button", "Open"));
        QObject::connect(open, &KNotificationAction::activated, &app, [show, state, box, n] {
            if (!n->xdgActivationToken().isEmpty()) {
                qputenv("XDG_ACTIVATION_TOKEN", n->xdgActivationToken().toUtf8());
            }
            if (!box.isEmpty()) {
                Q_EMIT state->boxRequested(box);
            }
            show();
        });
        QObject::connect(n, &KNotification::closed, &app, [&grace, leave] {
            grace.stop();
            /* Its own button shows the window after this. */
            QTimer::singleShot(0, qApp, leave);
        });
        n->sendEvent();
    });

    QObject::connect(&service, &KDBusService::activateRequested, &app, [&](const QStringList &arguments) {
        QCommandLineParser again;
        again.addOption(newOption);
        if (again.parse(arguments)) {
            request(again);
        }
        show();
    });
    state->refresh();
    request(parser);
    return QApplication::exec();
}
