/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-appimage — AppImage
 */

#include "installer.h"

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
    /* The window hides while kdos-appbox still works or its box is open; the
     * program ends when Main.qml or Installer::finished says so. */
    QApplication::setQuitOnLastWindowClosed(false);
    KLocalizedString::setApplicationDomain("kdos-appimage");

    KAboutData about(QStringLiteral("kdos-appimage"),
                     i18nc("@title the application's name", "AppImage"),
                     QStringLiteral(KDOS_APPIMAGE_VERSION),
                     i18n("Install an AppImage in a box, or run it once"),
                     KAboutLicense::MIT);
    about.setHomepage(QStringLiteral("https://kdos.dev/"));
    about.setOrganizationDomain(QByteArrayLiteral("kdos.io"));
    about.setDesktopFileName(QStringLiteral("io.kdos.appimage"));
    KAboutData::setApplicationData(about);
    QApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("application-x-executable")));

    QCommandLineParser parser;
    about.setupCommandLine(&parser);
    parser.addPositionalArgument(QStringLiteral("file"), i18n("The AppImage"), QStringLiteral("file"));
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
    auto *installer = engine.singletonInstance<Kdos::Installer *>("org.kdos.appimage", "Installer");
    QObject::connect(installer, &Kdos::Installer::finished, &app, &QCoreApplication::quit, Qt::QueuedConnection);
    installer->setFile(url.toLocalFile());
    engine.loadFromModule("org.kdos.appimage", "Main");
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }
    return QApplication::exec();
}
