/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-windows-program — Windows Program
 */

#include "advisor.h"

#include <KAboutData>
#include <KLocalizedQmlContext>
#include <KLocalizedString>

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QUrl>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    KLocalizedString::setApplicationDomain("kdos-migrate");

    KAboutData about(QStringLiteral("kdos-windows-program"),
                     i18nc("@title the application's name", "Windows Program"),
                     QStringLiteral(KDOS_MIGRATE_VERSION),
                     i18n("What to use on KDOS instead of a Windows program"),
                     KAboutLicense::MIT);
    about.setHomepage(QStringLiteral("https://kdos.dev/"));
    about.setOrganizationDomain(QByteArrayLiteral("kdos.io"));
    about.setDesktopFileName(QStringLiteral("io.kdos.windows-program"));
    KAboutData::setApplicationData(about);
    QApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("application-x-ms-dos-executable")));

    QCommandLineParser parser;
    about.setupCommandLine(&parser);
    parser.addPositionalArgument(QStringLiteral("file"), i18n("The Windows program"), QStringLiteral("file"));
    parser.process(app);
    about.processCommandLine(&parser);
    if (parser.positionalArguments().size() != 1) {
        parser.showHelp(2);
    }

    /* The desktop style, so the controls are the session's own; an explicit
     * QT_QUICK_CONTROLS_STYLE wins. */
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }

    QQmlApplicationEngine engine;
    KLocalization::setupLocalizedContext(&engine);
    /* A path or a file: address; the desktop entry asks for a path. */
    const QUrl url = QUrl::fromUserInput(parser.positionalArguments().constFirst(), QDir::currentPath(), QUrl::AssumeLocalFile);
    engine.singletonInstance<Kdos::Advisor *>("org.kdos.windowsprogram", "Advisor")->setFile(url.toLocalFile());
    engine.loadFromModule("org.kdos.windowsprogram", "Program");
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }
    return QApplication::exec();
}
