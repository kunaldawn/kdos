/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-webapps — Web Apps
 */

#include "webapps.h"

#include <KAboutData>
#include <KDBusService>
#include <KLocalizedQmlContext>
#include <KLocalizedString>

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QWindow>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    KLocalizedString::setApplicationDomain("kdos-webapps");

    KAboutData about(QStringLiteral("kdos-webapps"),
                     i18nc("@title the application's name", "Web Apps"),
                     QStringLiteral(KDOS_WEBAPPS_VERSION),
                     i18n("Sites as applications, each in a window of its own"),
                     KAboutLicense::MIT);
    about.setHomepage(QStringLiteral("https://kdos.dev/"));
    about.setOrganizationDomain(QByteArrayLiteral("kdos.io"));
    about.setDesktopFileName(QStringLiteral("io.kdos.webapps"));
    KAboutData::setApplicationData(about);
    QApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("applications-internet")));

    QCommandLineParser parser;
    about.setupCommandLine(&parser);
    const QCommandLineOption add(QStringLiteral("add"), i18n("Add a site: its address, or the name of a suggested one"), QStringLiteral("site"));
    parser.addOption(add);
    parser.process(app);
    about.processCommandLine(&parser);

    /* One window, so that two lists never disagree. */
    KDBusService service(KDBusService::Unique);

    /* The desktop style, so the controls are the session's own; an explicit
     * QT_QUICK_CONTROLS_STYLE wins. */
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }

    QQmlApplicationEngine engine;
    KLocalization::setupLocalizedContext(&engine);
    auto *apps = engine.singletonInstance<Kdos::WebApps *>("org.kdos.webapps", "WebApps");
    engine.loadFromModule("org.kdos.webapps", "Main");
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }
    QObject::connect(&service, &KDBusService::activateRequested, &app, [&engine, &add, apps](const QStringList &arguments) {
        QCommandLineParser again;
        again.addOption(add);
        if (again.parse(arguments) && again.isSet(add)) {
            apps->add(again.value(add));
        }
        if (auto *w = qobject_cast<QWindow *>(engine.rootObjects().constFirst())) {
            w->show();
            w->raise();
            w->requestActivate();
        }
    });
    apps->refresh();
    if (parser.isSet(add)) {
        apps->add(parser.value(add));
    }
    return QApplication::exec();
}
