/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-about — About KDOS
 */

#include "about.h"

#include <KAboutData>
#include <KDBusService>
#include <KLocalizedQmlContext>
#include <KLocalizedString>

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlExtensionPlugin>
#include <QQuickStyle>
#include <QWindow>

#include <cstdio>

Q_IMPORT_QML_PLUGIN(org_kdos_aboutPlugin)

using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    KLocalizedString::setApplicationDomain("kdos-about");

    KAboutData about(u"kdos-about"_s,
                     i18nc("@title the application's name", "About KDOS"),
                     QStringLiteral(KDOS_ABOUT_VERSION),
                     i18n("The release, its licences and its credits"),
                     KAboutLicense::MIT);
    about.setHomepage(u"https://kdos.dev/"_s);
    about.setOrganizationDomain(QByteArrayLiteral("kdos.io"));
    about.setDesktopFileName(u"io.kdos.about"_s);
    KAboutData::setApplicationData(about);
    QApplication::setWindowIcon(QIcon::fromTheme(u"distributor-logo-kdos"_s));

    QCommandLineParser parser;
    about.setupCommandLine(&parser);
    const QCommandLineOption pageOption(u"page"_s, i18n("Open at a page: overview, licences or credits"), u"page"_s, u"overview"_s);
    parser.addOption(pageOption);
    parser.process(app);
    about.processCommandLine(&parser);
    /* Before the service below hands the request to a window already open,
     * so a wrong word is answered where it was typed. */
    if (!Kdos::About::pages().contains(parser.value(pageOption))) {
        std::fprintf(stderr, "kdos-about: no page '%s' (overview, licences, credits)\n", qPrintable(parser.value(pageOption)));
        return 2;
    }

    KDBusService service(KDBusService::Unique);

    /* The desktop style, so the controls are the session's own; an explicit
     * QT_QUICK_CONTROLS_STYLE wins. */
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(u"org.kde.desktop"_s);
    }

    QQmlApplicationEngine engine;
    KLocalization::setupLocalizedContext(&engine);
    auto *state = engine.singletonInstance<Kdos::About *>("org.kdos.about", "About");
    engine.setInitialProperties({{u"startPage"_s, parser.value(pageOption)}});
    engine.loadFromModule("org.kdos.about", "Main");
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }
    QObject::connect(&service, &KDBusService::activateRequested, &app, [&engine, &pageOption, state](const QStringList &arguments) {
        QCommandLineParser again;
        again.addOption(pageOption);
        if (again.parse(arguments) && again.isSet(pageOption)) {
            Q_EMIT state->pageRequested(again.value(pageOption));
        }
        if (auto *w = qobject_cast<QWindow *>(engine.rootObjects().constFirst())) {
            w->show();
            w->raise();
            w->requestActivate();
        }
    });
    state->load();
    return QApplication::exec();
}
