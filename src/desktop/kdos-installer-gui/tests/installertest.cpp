/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   installertest — the answer file, the event stream, the console's log
 *   and the Install page's console, the layout list, the live session's
 *   layout files and a filtered layout list's keys, the password pairs'
 *   keyboard path, the Account page's radio group, the application tree's
 *   ticks, filter, locks and picks, the resolution's timing, the
 *   Applications page's keyboard path, names and unknown sizes, where its
 *   "Will be installed" panel sits and its package list's keys, the accent
 *   cards' radio group, the window's Quit, when it announces a page change,
 *   the Done page's message and why Next is disabled, Quit's description
 *   held while it has the focus, what the erase
 *   prompt's buttons say, the release's name, the step marks, the Welcome
 *   banner's room and the time zone's accessible name
 *
 * The fixtures under fixtures/ are kinstall's own output: two streams a real
 * `kinstall --events json` wrote (refused answers; a dry run stopped for not
 * being root) and one success in the same shape. Beside them, an apps dump
 * and a resolve dump in the shapes `--dump apps --json` and `--dump resolve
 * --json` print, a rules list, an XKB symbols directory holding `us` and
 * `de` only, a zone1970.tab, and two mounts tables, the live medium's and an
 * installed machine's.
 *
 * The Welcome, Install, Done, Encryption, Account, Look and Applications
 * pages, the step mark, and the wizard window with stand-ins for its pages, are
 * loaded from the source tree's qml/, with a Backend that holds what each
 * reads and nothing else, under the style the installer ships with, and
 * driven with keys; the pages in a window of the installer's default size,
 * and the narrowest where a page changes its layout for it. The
 * Applications page's Backend hands it a real one's tree, answers and
 * resolution, that Backend running a stand-in kinstall written for the test.
 */

#include "answers.h"
#include "apptreemodel.h"
#include "backend.h"
#include "eventstream.h"
#include "keyboardmodel.h"
#include "logmodel.h"

#include <algorithm>

#include <KConfig>
#include <KConfigGroup>
#include <KConfigWatcher>
#include <KFormat>
#include <KSharedConfig>

#include <QAbstractItemModelTester>
#include <QAccessible>
#include <QDBusConnection>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QRegularExpression>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSet>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QWindow>

using namespace Kdos;

/* The pages' i18n(), i18nc(), i18np() and i18ncp(), as KLocalizedContext
 * gives them: the text with its arguments filled in, untranslated, the
 * plural form chosen by the count alone. */
class PageStrings : public QObject
{
    Q_OBJECT
public:
    Q_INVOKABLE QString i18n(const QString &text, const QVariant &a = {}, const QVariant &b = {}, const QVariant &c = {}) const
    {
        return fill(fill(text, a, b), c, {});
    }
    Q_INVOKABLE QString i18nc(const QString &, const QString &text, const QVariant &a = {}, const QVariant &b = {}, const QVariant &c = {}) const
    {
        return fill(fill(text, a, b), c, {});
    }
    Q_INVOKABLE QString i18np(const QString &one, const QString &many, int n, const QVariant &a = {}, const QVariant &b = {}) const
    {
        return fill(fill(n == 1 ? one : many, n, a), b, {});
    }
    Q_INVOKABLE QString i18ncp(const QString &, const QString &one, const QString &many, int n, const QVariant &a = {}, const QVariant &b = {},
                               const QVariant &c = {}) const
    {
        return fill(fill(n == 1 ? one : many, n, a), b, c);
    }

private:
    static QString fill(QString text, const QVariant &a, const QVariant &b)
    {
        if (a.isValid()) {
            text = text.arg(a.toString());
        }
        if (b.isValid()) {
            text = text.arg(b.toString());
        }
        return text;
    }
};

class InstallerTest : public QObject
{
    Q_OBJECT

private:
    static QByteArray fixture(const char *name)
    {
        QFile f(QStringLiteral(FIXTURES_DIR "/") + QLatin1String(name));
        if (!f.open(QIODevice::ReadOnly)) {
            qFatal("missing fixture %s", name);
        }
        return f.readAll();
    }

    static void write(const QString &path, const QByteArray &text)
    {
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly) || f.write(text) != text.size()) {
            qFatal("cannot write %s", qPrintable(path));
        }
    }

    /* The wizard window, Main.qml from the source tree, with stand-ins for
     * its pages, each named by its objectName, and a Backend holding what
     * the window reads. */
    /* With `realInstall`, the Install and Done pages are InstallPage.qml
     * and DonePage.qml and the components they use from the source tree,
     * and Backend's events are the root context's `installStream`. */
    static void writeWizard(const QTemporaryDir &dir, bool realInstall = false)
    {
        const QString mod = dir.filePath(QStringLiteral("org/kdos/installer"));
        if (!QDir().mkpath(mod)) {
            qFatal("cannot make %s", qPrintable(mod));
        }
        if (!QFile::copy(QStringLiteral(FIXTURES_DIR "/../../qml/Main.qml"), mod + QStringLiteral("/Main.qml"))) {
            qFatal("cannot copy Main.qml");
        }
        if (!QFile::copy(QStringLiteral(FIXTURES_DIR "/../../qml/StepMark.qml"), mod + QStringLiteral("/StepMark.qml"))) {
            qFatal("cannot copy StepMark.qml");
        }
        QByteArray qmldir = "module org.kdos.installer\nMain 1.0 Main.qml\nStepMark 1.0 StepMark.qml\nsingleton Backend 1.0 Backend.qml\n";
        if (realInstall) {
            for (const char *f : {"WizardPage", "WarningList", "ConsoleView", "InstallPage", "DonePage"}) {
                const QString file = QLatin1String(f) + QStringLiteral(".qml");
                if (!QFile::copy(QStringLiteral(FIXTURES_DIR "/../../qml/") + file, mod + QLatin1Char('/') + file)) {
                    qFatal("cannot copy %s", f);
                }
                qmldir += QByteArray(f) + " 1.0 " + QByteArray(f) + ".qml\n";
            }
        }
        for (const char *p : {"WelcomePage", "KeyboardPage", "DiskPage", "EncryptionPage", "AccountPage", "LookPage", "AppsPage", "SummaryPage",
                              "RepairPage", "InstallPage", "DonePage"}) {
            const QByteArray name(p);
            if (realInstall && (name == "InstallPage" || name == "DonePage")) {
                continue;
            }
            write(mod + QLatin1Char('/') + QLatin1String(p) + QStringLiteral(".qml"),
                  "import QtQuick\n"
                  "import QtQuick.Controls as QQC2\n"
                  "Item {\n"
                  "    objectName: \""
                      + name + "\"\n"
                  "    property string heading\n"
                  "    property bool complete: true\n"
                  "    property string problem\n"
                  "    signal entered()\n"
                  "    signal retry()\n"
                      + QByteArray(name == "WelcomePage" ? "    signal repair()\n" : "")
                      + QByteArray(name == "RepairPage" ? "    function clear() {}\n" : "")
                      + QByteArray(name == "KeyboardPage" ? "    QQC2.TextField { objectName: \"search\" }\n" : "")
                      + QByteArray(name == "InstallPage" ? "    property var clock\n" : "") + "}\n");
            qmldir += name + " 1.0 " + name + ".qml\n";
        }
        write(mod + QStringLiteral("/qmldir"), qmldir);
        write(mod + QStringLiteral("/Backend.qml"),
              "pragma Singleton\n"
              "import QtQuick\n"
              "QtObject {\n"
              "    signal installFinished(bool ok)\n"
              "    property var probe: ({ disks: [] })\n"
              "    property bool installing: false\n"
              "    property bool busy: false\n"
              "    property string error\n"
              "    property string logPath: \"/var/log/kinstall.log\"\n"
              + QByteArray(realInstall ? "    property var events: installStream\n"
                                       "    function startInstall() {}\n"
                                       "    function saveLog(url) { return true; }\n"
                                       "    function logReadable() { return true; }\n"
                                       "    function openLog() {}\n"
                                       "    function reboot() {}\n"
                                     : "    property QtObject events: QtObject { property bool started: false }\n")
              + "    property QtObject answers: QtObject {\n"
              "        property string plan: \"wipe\"\n"
              "        property string disk\n"
              "        property string root\n"
              "        property bool oem: false\n"
              "        property bool autologin: false\n"
              "        property bool autologinLock: false\n"
              "        property bool luks: false\n"
              "    }\n"
              "    function refreshProbe() {}\n"
              "    function refreshHardware() {}\n"
              "    function refreshLook() {}\n"
              "    function refreshApps() {}\n"
              "    function formatSize(b) { return b + \" B\"; }\n"
              "    function diskName(p) { return p; }\n"
              "    function diskErased(p) { return \"\"; }\n"
              "}\n");
        write(dir.filePath(QStringLiteral("main.qml")), "import org.kdos.installer\nMain {}\n");
    }

    /* The Install page, InstallPage.qml and the components it uses from the
     * source tree, in a window `units` grid units wide, with a Backend whose
     * events are the window's `stream`. lastRowShown(view) says whether a
     * view's last row is made and on screen, lastRowText(view) what it says. */
    static void writeInstallPage(const QTemporaryDir &dir, int units)
    {
        const QString mod = dir.filePath(QStringLiteral("org/kdos/installer"));
        if (!QDir().mkpath(mod)) {
            qFatal("cannot make %s", qPrintable(mod));
        }
        const QString src = QStringLiteral(FIXTURES_DIR "/../../qml/");
        for (const char *f : {"WizardPage.qml", "WarningList.qml", "ConsoleView.qml", "StepMark.qml", "InstallPage.qml"}) {
            if (!QFile::copy(src + QLatin1String(f), mod + QLatin1Char('/') + QLatin1String(f))) {
                qFatal("cannot copy %s", f);
            }
        }
        write(mod + QStringLiteral("/qmldir"),
              "module org.kdos.installer\n"
              "WizardPage 1.0 WizardPage.qml\n"
              "WarningList 1.0 WarningList.qml\n"
              "ConsoleView 1.0 ConsoleView.qml\n"
              "StepMark 1.0 StepMark.qml\n"
              "InstallPage 1.0 InstallPage.qml\n"
              "singleton Backend 1.0 Backend.qml\n");
        write(mod + QStringLiteral("/Backend.qml"),
              "pragma Singleton\n"
              "import QtQuick\n"
              "QtObject {\n"
              "    property var events: null\n"
              "    property bool installing: true\n"
              "    function startInstall() {}\n"
              "    function saveLog(url) { return true; }\n"
              "}\n");
        write(dir.filePath(QStringLiteral("main.qml")),
              "import QtQuick\n"
              "import QtQuick.Window\n"
              "import org.kde.kirigami as Kirigami\n"
              "import org.kdos.installer\n"
              "Window {\n"
              "    width: Kirigami.Units.gridUnit * "
                  + QByteArray::number(units)
                  + "\n"
                    "    height: 720\n"
                    "    visible: true\n"
                    "    property var stream: null\n"
                    "    onStreamChanged: Backend.events = stream\n"
                    "    property var page: loader.item\n"
                    "    readonly property real gridUnit: Kirigami.Units.gridUnit\n"
                    "    function leftOf(item) { return item.mapToItem(null, 0, 0).x; }\n"
                    "    function topOf(item) { return item.mapToItem(null, 0, 0).y; }\n"
                    "    function lastRowShown(view) {\n"
                    "        const row = view.itemAtIndex(view.count - 1);\n"
                    "        return row !== null && row.y < view.contentY + view.height && row.y + row.height > view.contentY;\n"
                    "    }\n"
                    "    function lastRowText(view) {\n"
                    "        const row = view.itemAtIndex(view.count - 1);\n"
                    "        return row === null ? \"\" : row.text;\n"
                    "    }\n"
                    "    Loader {\n"
                    "        id: loader\n"
                    "        anchors.fill: parent\n"
                    "        active: Backend.events !== null\n"
                    "        sourceComponent: InstallPage {}\n"
                    "    }\n"
                    "}\n");
    }

    /* An item's Accessible attached object, where QML set one. */
    static QObject *accessible(QObject *item)
    {
        for (QObject *c : item->children()) {
            if (qstrcmp(c->metaObject()->className(), "QQuickAccessibleAttached") == 0) {
                return c;
            }
        }
        return nullptr;
    }

    /* What the window tells a screen reader while this lives: accessibility
     * is switched on, as a running bridge switches it on, and the focus and
     * announcement events Qt would hand the bridge are kept here instead,
     * each announcement with the milliseconds since the capture began. */
    struct A11yCapture {
        struct Said {
            QString text;
            qint64 at;
        };
        static A11yCapture *&current()
        {
            static A11yCapture *c = nullptr;
            return c;
        }
        static void record(QAccessibleEvent *e)
        {
            A11yCapture *c = current();
            if (!c) {
                return;
            }
            if (e->type() == QAccessible::Focus) {
                c->focused << QPointer<QObject>(e->object());
            } else if (e->type() == QAccessible::Announcement) {
                c->said << Said{static_cast<QAccessibleAnnouncementEvent *>(e)->message(), c->clock.elapsed()};
            } else if (e->type() == QAccessible::DescriptionChanged) {
                c->described << QPointer<QObject>(e->object());
            }
        }
        QList<QPointer<QObject>> focused;
        QList<QPointer<QObject>> described;
        QList<Said> said;
        QElapsedTimer clock;
        const bool wasActive = QAccessible::isActive();
        QAccessible::UpdateHandler saved = nullptr;
        A11yCapture()
        {
            clock.start();
            current() = this;
            saved = QAccessible::installUpdateHandler(&A11yCapture::record);
            QAccessible::setActive(true);
        }
        ~A11yCapture()
        {
            QAccessible::installUpdateHandler(saved);
            QAccessible::setActive(wasActive);
            current() = nullptr;
        }
        QStringList texts() const
        {
            QStringList out;
            for (const Said &s : said) {
                out << s.text;
            }
            return out;
        }
    };

    /* The apps dump fixture, as Backend hands it over. */
    static QVariantMap appsDump()
    {
        return QJsonDocument::fromJson(fixture("apps.json")).object().toVariantMap();
    }

    static QJsonObject resolveDump(const char *name = "resolve.json")
    {
        return QJsonDocument::fromJson(fixture(name)).object();
    }

    /* The first row under `parent`, depth first, whose id is `id`. */
    static QModelIndex row(const QAbstractItemModel &m, const char *id, const QModelIndex &parent = QModelIndex())
    {
        for (int r = 0; r < m.rowCount(parent); ++r) {
            const QModelIndex i = m.index(r, 0, parent);
            if (i.data(AppTreeModel::IdRole).toString() == QLatin1String(id)) {
                return i;
            }
            const QModelIndex c = row(m, id, i);
            if (c.isValid()) {
                return c;
            }
        }
        return {};
    }

    static Qt::CheckState check(const QModelIndex &i)
    {
        return static_cast<Qt::CheckState>(i.data(AppTreeModel::CheckRole).toInt());
    }

    static QMap<QString, QString> parse(const QString &text)
    {
        QMap<QString, QString> m;
        for (const QString &l : text.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            const qsizetype eq = l.indexOf(QLatin1Char('='));
            if (eq <= 0) {
                qFatal("not a key = value line: %s", qPrintable(l));
            }
            const QString k = l.left(eq).trimmed();
            if (m.contains(k)) {
                qFatal("key twice: %s", qPrintable(k));
            }
            m.insert(k, l.mid(eq + 1).trimmed());
        }
        return m;
    }

    /* A stand-in for kinstall in `dir`, run as Backend runs kinstall: each
     * call is a line of `calls`, its process id and its arguments, and its
     * standard input is kept as `stdin.<pid>`. `--dump apps` answers with
     * the apps fixture, `--dump resolve` with the fixture `resolve` after
     * `delay` seconds, or with an exit status of 1 when `resolve` is null,
     * and every other dump with {}. Beside it is a pkexec that refuses. */
    static QString fakeKinstall(const QTemporaryDir &dir, const char *resolve, const char *delay = "0")
    {
        const QString path = dir.filePath(QStringLiteral("kinstall"));
        const QByteArray fixtures(FIXTURES_DIR);
        const QByteArray answer = resolve ? "sleep " + QByteArray(delay) + "; cat '" + fixtures + "/" + resolve + "'"
                                          : QByteArray("echo 'no such dump: resolve' >&2; exit 1");
        write(path,
              "#!/bin/sh\n"
              "d='" + dir.path().toUtf8()
                  + "'\n"
                    "echo \"$$ $*\" >> \"$d/calls\"\n"
                    "cat > \"$d/stdin.$$\"\n"
                    "case \"$*\" in\n"
                    "*'--dump apps'*) cat '"
                  + fixtures + "/apps.json' ;;\n"
                  + "*'--dump resolve'*) " + answer + " ;;\n"
                  + "*) echo '{}' ;;\n"
                    "esac\n");
        const QString pkexec = dir.filePath(QStringLiteral("pkexec"));
        write(pkexec, "#!/bin/sh\ncat > /dev/null\nexit 126\n");
        for (const QString &p : {path, pkexec}) {
            if (!QFile::setPermissions(p, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner)) {
                qFatal("cannot make %s executable", qPrintable(p));
            }
        }
        return path;
    }

    /* A directory first on PATH while this lives: the stand-in pkexec
     * fakeKinstall() leaves there refuses every request as a dismissed one,
     * so a dump Backend would run as root runs the stand-in kinstall as
     * this user, and no pkexec of the image's runs. */
    struct PathFront {
        const QByteArray saved = qgetenv("PATH");
        explicit PathFront(const QTemporaryDir &dir)
        {
            qputenv("PATH", QByteArray(dir.path().toUtf8() + ':' + saved));
        }
        ~PathFront()
        {
            qputenv("PATH", saved);
        }
    };

    /* The stand-in's calls of one dump, in order: each its process id and
     * its arguments. */
    static QList<QStringList> calls(const QTemporaryDir &dir, const char *dump)
    {
        QList<QStringList> out;
        QFile f(dir.filePath(QStringLiteral("calls")));
        if (!f.open(QIODevice::ReadOnly)) {
            return out;
        }
        for (const QString &l : QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            const QStringList w = l.split(QLatin1Char(' '));
            if (w.contains(QLatin1String(dump))) {
                out << w;
            }
        }
        return out;
    }

    /* What one call of the stand-in read on its standard input. */
    static QString input(const QTemporaryDir &dir, const QStringList &call)
    {
        QFile f(dir.filePath(QStringLiteral("stdin.") + call.value(0)));
        return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
    }

    /* The Applications page from the source tree in a window `px` pixels
     * wide at the shipped font, whose grid unit is 18 pixels, scaled to the
     * grid unit of this run: the page beside the wizard's step list, its
     * separator and the page margins, as Main.qml places it, under a
     * Backend that hands the page `real`'s tree, apps, answers and
     * resolution, and `plan` as the plan. */
    static QWindow *loadAppsPage(QQmlApplicationEngine &engine, PageStrings &strings, const QTemporaryDir &dir, Backend &real, int px,
                                 const QByteArray &plan = "({})")
    {
        const QString mod = dir.filePath(QStringLiteral("org/kdos/installer"));
        if (!QDir().mkpath(mod)) {
            qFatal("cannot make %s", qPrintable(mod));
        }
        const QString src = QStringLiteral(FIXTURES_DIR "/../../qml/");
        for (const char *f : {"WizardPage.qml", "AppsPage.qml"}) {
            if (!QFile::copy(src + QLatin1String(f), mod + QLatin1Char('/') + QLatin1String(f))) {
                qFatal("cannot copy %s", f);
            }
        }
        write(mod + QStringLiteral("/qmldir"),
              "module org.kdos.installer\n"
              "WizardPage 1.0 WizardPage.qml\n"
              "AppsPage 1.0 AppsPage.qml\n"
              "singleton Backend 1.0 Backend.qml\n");
        write(mod + QStringLiteral("/Backend.qml"),
              "pragma Singleton\n"
              "import QtQuick\n"
              "QtObject {\n"
              "    readonly property QtObject real: realBackend\n"
              "    readonly property var appTree: real.appTree\n"
              "    readonly property var apps: real.apps\n"
              "    readonly property var answers: real.answers\n"
              "    readonly property var resolution: real.resolution\n"
              "    readonly property bool resolving: real.resolving\n"
              "    readonly property bool networkSettingsRunning: false\n"
              "    readonly property var plan: "
                  + plan
                  + "\n"
                    "    function refreshApps() { real.refreshApps(); }\n"
                    "    function checkPlan() {}\n"
                    "    function resolve() { real.resolve(); }\n"
                    "    function openNetworkSettings() {}\n"
                    "    function formatSize(b, p) { return real.formatSize(b, p === undefined ? 1 : p); }\n"
                    "}\n");
        write(dir.filePath(QStringLiteral("main.qml")),
              "import QtQuick\n"
              "import QtQuick.Window\n"
              "import org.kde.kirigami as Kirigami\n"
              "import org.kdos.installer\n"
              "Window {\n"
              "    width: Math.round("
                  + QByteArray::number(px)
                  + " * Kirigami.Units.gridUnit / 18)\n"
                    "    height: 752\n"
                    "    visible: true\n"
                    "    AppsPage {\n"
                    "        objectName: \"page\"\n"
                    "        x: Kirigami.Units.gridUnit * 11 + 1 + Kirigami.Units.largeSpacing * 2\n"
                    "        width: parent.width - x - Kirigami.Units.largeSpacing * 2\n"
                    "        height: parent.height\n"
                    "    }\n"
                    "}\n");
        engine.rootContext()->setContextObject(&strings);
        engine.rootContext()->setContextProperty(QStringLiteral("realBackend"), &real);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        if (engine.rootObjects().size() != 1) {
            return nullptr;
        }
        return qobject_cast<QWindow *>(engine.rootObjects().constFirst());
    }

    /* Every item drawn under `item`, in the visual tree: a view's delegates
     * are its content item's children, never its QObject children. */
    static void walk(QQuickItem *item, QList<QQuickItem *> &out)
    {
        const QList<QQuickItem *> children = item->childItems();
        for (QQuickItem *c : children) {
            out << c;
            walk(c, out);
        }
    }

    static QList<QQuickItem *> drawn(QWindow *window)
    {
        QList<QQuickItem *> out;
        if (auto *w = qobject_cast<QQuickWindow *>(window)) {
            walk(w->contentItem(), out);
        }
        return out;
    }

    /* The text of every text item in the window that is shown. */
    static QStringList shownTexts(QWindow *window)
    {
        QStringList out;
        const QList<QQuickItem *> items = drawn(window);
        for (QQuickItem *item : items) {
            if (item->isVisible() && item->inherits("QQuickText")) {
                out << item->property("text").toString();
            }
        }
        return out;
    }

    /* The item in the window named `name`, or null. */
    static QQuickItem *named(QWindow *window, const QString &name)
    {
        const QList<QQuickItem *> items = drawn(window);
        for (QQuickItem *item : items) {
            if (item->objectName() == name) {
                return item;
            }
        }
        return nullptr;
    }

private Q_SLOTS:
    /* The pages run under the style the installer ships with, as main.cpp
     * sets it: the mnemonics and the focus a dialog opens on are the
     * style's, and the plain style has neither. */
    void initTestCase()
    {
        if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
            qputenv("QT_QUICK_CONTROLS_STYLE", "org.kde.desktop");
        }
    }

    void answerFile()
    {
        Answers a;
        a.setProperty("disk", QStringLiteral("/dev/vda"));
        a.setProperty("username", QStringLiteral("ann"));
        a.setProperty("fullname", QStringLiteral("Ann Lee"));
        a.setProperty("password", QStringLiteral("s3cret\nroot_password = x"));
        a.setProperty("xkbLayout", QStringLiteral("de"));
        a.setProperty("theme", QStringLiteral("amber"));
        a.setProperty("desk", QStringLiteral("tiling"));
        const auto m = parse(a.toText());
        QCOMPARE(m.value(QStringLiteral("disk")), QStringLiteral("/dev/vda"));
        QCOMPARE(m.value(QStringLiteral("plan")), QStringLiteral("wipe"));
        QCOMPARE(m.value(QStringLiteral("lvm")), QStringLiteral("1"));
        QCOMPARE(m.value(QStringLiteral("xkb_layout")), QStringLiteral("de"));
        QVERIFY(!m.contains(QStringLiteral("keymap")));
        QCOMPARE(m.value(QStringLiteral("theme")), QStringLiteral("amber"));
        QCOMPARE(m.value(QStringLiteral("desk")), QStringLiteral("tiling"));
        QCOMPARE(m.value(QStringLiteral("reboot")), QStringLiteral("0"));
        QCOMPARE(m.value(QStringLiteral("apps")), QStringLiteral("none"));
        QCOMPARE(m.value(QStringLiteral("ports")), QStringLiteral("none"));
        /* A line break in a value is flattened, never a second key. */
        QVERIFY(!m.contains(QStringLiteral("root_password")));
        QCOMPARE(m.value(QStringLiteral("autologin")), QStringLiteral("no"));

        a.setProperty("autologin", true);
        QCOMPARE(parse(a.toText()).value(QStringLiteral("autologin")), QStringLiteral("no"));
        a.setProperty("luks", true);
        a.setProperty("luksPassphrase", QStringLiteral("pp"));
        QCOMPARE(parse(a.toText()).value(QStringLiteral("autologin")), QStringLiteral("yes"));
        QCOMPARE(parse(a.toText()).value(QStringLiteral("luks_passphrase")), QStringLiteral("pp"));

        QCOMPARE(parse(a.toText()).value(QStringLiteral("luks_console_ack")), QStringLiteral("0"));
        a.setProperty("luksConsoleAck", true);
        QCOMPARE(parse(a.toText()).value(QStringLiteral("luks_console_ack")), QStringLiteral("1"));

        a.setProperty("oem", true);
        const auto o = parse(a.toText());
        QCOMPARE(o.value(QStringLiteral("oem")), QStringLiteral("1"));
        QVERIFY(!o.contains(QStringLiteral("username")));
        QVERIFY(!o.contains(QStringLiteral("password")));

        /* Native groups are their own key: an id the catalogue shares
         * (office) names the native group there, never a boxed one. */
        a.setPicks({{QStringLiteral("groups"), QStringList{QStringLiteral("office")}},
                    {QStringLiteral("ports"), QStringList{QStringLiteral("krita"), QStringLiteral("gimp")}},
                    {QStringLiteral("apps"), QStringList{QStringLiteral("dev"), QStringLiteral("app.scribus")}}});
        const auto p = parse(a.toText());
        QCOMPARE(p.value(QStringLiteral("groups")), QStringLiteral("office"));
        QCOMPARE(p.value(QStringLiteral("ports")), QStringLiteral("krita gimp"));
        QCOMPARE(p.value(QStringLiteral("apps")), QStringLiteral("dev app.scribus"));
    }

    /* The probe is asked again whenever the box store's fate changes: the
     * alien-app box, OEM, and a user name becoming or ceasing to be kdos,
     * the Account page's answers coming after the Disk page's probe. Any
     * other name change leaves the key alone. */
    void probeKeyFollowsStoreKept()
    {
        Answers a;
        QVERIFY(!a.storeKept());
        const QString unnamed = a.probeKey();
        a.setProperty("username", QStringLiteral("ann"));
        QCOMPARE(a.probeKey(), unnamed);
        a.setProperty("username", QStringLiteral("kdos"));
        QVERIFY(a.storeKept());
        const QString kept = a.probeKey();
        QVERIFY(kept != unnamed);
        a.setProperty("oem", true);
        QVERIFY(!a.storeKept());
        QCOMPARE(a.probeKey(), unnamed);
        a.setProperty("oem", false);
        QCOMPARE(a.probeKey(), kept);
        a.setProperty("alienApps", false);
        QVERIFY(!a.storeKept());
        QCOMPARE(a.probeKey(), unnamed);
        a.setProperty("alienApps", true);
        a.setProperty("username", QStringLiteral("bob"));
        QCOMPARE(a.probeKey(), unnamed);
    }

    /* Whether the store is kept waits on the account's name only while no
     * name is given, the alien app library is wanted and the install is
     * not OEM. */
    void storeUndecidedUntilNamed()
    {
        Answers a;
        QVERIFY(a.storeUndecided());
        a.setProperty("username", QStringLiteral("kdos"));
        QVERIFY(!a.storeUndecided());
        a.setProperty("username", QStringLiteral("ann"));
        QVERIFY(!a.storeUndecided());
        a.setProperty("username", QString());
        a.setProperty("oem", true);
        QVERIFY(!a.storeUndecided());
        a.setProperty("oem", false);
        a.setProperty("alienApps", false);
        QVERIFY(!a.storeUndecided());
    }

    /* kb_keymap_misses' rule, on a dump's `differ` and `same`: ASCII in
     * `differ` and anything else outside `same` is a miss, each named once,
     * a control character as U+FFFD. */
    void consoleMisses()
    {
        const QVariantMap de{{QStringLiteral("differ"), QStringLiteral("^`")}, {QStringLiteral("same"), QStringLiteral("äöüß")}};
        QCOMPARE(Backend::keymapMisses(de, QStringLiteral("Grüße-zZ~")), QString());
        QCOMPARE(Backend::keymapMisses(de, QStringLiteral("a^b^€")), QStringLiteral("^€"));
        QCOMPARE(Backend::keymapMisses(de, QStringLiteral("a\tb")), QString(QChar(0xfffd)));
        QCOMPARE(Backend::keymapMisses(QVariantMap(), QStringLiteral("abc")), QString());
        QCOMPARE(Backend::keymapMisses(QVariantMap(), QStringLiteral("é𝄞")), QStringLiteral("é𝄞"));
    }

    void names()
    {
        QCOMPARE(Answers::suggestUsername(QStringLiteral("  José Álvarez")), QStringLiteral("jose"));
        QCOMPARE(Answers::suggestUsername(QStringLiteral("2pac Shakur")), QStringLiteral("pac"));
        QVERIFY(Answers::usernameOk(QStringLiteral("ann")));
        QVERIFY(!Answers::usernameOk(QStringLiteral("Ann")));
        QVERIFY(!Answers::usernameOk(QStringLiteral("9lives")));
        QVERIFY(!Answers::usernameOk(QStringLiteral("-ann")));
        QVERIFY(Answers::usernameOk(QStringLiteral("_ann-")));
        QVERIFY(!Answers::usernameOk(QString(33, QLatin1Char('a'))));
        QCOMPARE(Answers::suggestUsername(QStringLiteral("-2-Ann")), QStringLiteral("ann"));
        QVERIFY(Answers::hostnameOk(QStringLiteral("kdos-box1")));
        QVERIFY(!Answers::hostnameOk(QStringLiteral("-kdos")));
        QVERIFY(!Answers::hostnameOk(QStringLiteral("a.b")));
        QVERIFY(!Answers::hostnameOk(QStringLiteral("kdos-")));
        QVERIFY(!Answers::hostnameOk(QString()));
        QVERIFY(Answers::hostnameOk(QStringLiteral("k")));
        QVERIFY(Answers::hostnameOk(QString(63, QLatin1Char('k'))));
        QVERIFY(!Answers::hostnameOk(QString(64, QLatin1Char('k'))));
        QVERIFY(Answers::fullnameOk(QStringLiteral("José Álvarez, Room 4")));
        QVERIFY(!Answers::fullnameOk(QStringLiteral("Ann:0:0")));
        QVERIFY(!Answers::fullnameOk(QStringLiteral("Ann\tLee")));
        QVERIFY(Answers::secretFits(QString(127, QLatin1Char('a'))));
        QVERIFY(!Answers::secretFits(QString(128, QLatin1Char('a'))));
        QVERIFY(!Answers::secretFits(QString(64, QChar(0xe9))));
        QVERIFY(Answers::fullnameFits(QString(31, QChar(0xe9)) + QLatin1Char('a')));
        QVERIFY(!Answers::fullnameFits(QString(32, QChar(0xe9))));
        QVERIFY(Answers::fitsAnswerFile(QStringLiteral("correct horse")));
        QVERIFY(!Answers::fitsAnswerFile(QStringLiteral(" leading")));
        QVERIFY(!Answers::fitsAnswerFile(QStringLiteral("trailing ")));
        QVERIFY(!Answers::fitsAnswerFile(QStringLiteral("two\nlines")));

        Answers a;
        a.setReservedNames({QStringLiteral("root"), QStringLiteral("sddm")});
        QVERIFY(a.usernameReserved(QStringLiteral("root")));
        QVERIFY(a.usernameReserved(QStringLiteral("sddm")));
        QVERIFY(!a.usernameReserved(QStringLiteral("ann")));
    }

    /* A group's box ticks every program under it, and unticks them all
     * again; the branch above follows. A program the live system holds
     * stays ticked through both. */
    void toggleGroupTicksAllMembers()
    {
        AppTreeModel m;
        QAbstractItemModelTester tester(&m, QAbstractItemModelTester::FailureReportingMode::QtTest);
        m.load(appsDump());
        QCOMPARE(m.rowCount(), 2);
        QCOMPARE(row(m, "native").data(AppTreeModel::KindRole).toString(), QStringLiteral("branch"));
        QSignalSpy picks(&m, &AppTreeModel::picksChanged);
        const QModelIndex graphics = row(m, "graphics");
        QVERIFY(graphics.isValid());
        QCOMPARE(graphics.data(AppTreeModel::KindRole).toString(), QStringLiteral("native"));
        QCOMPARE(m.rowCount(graphics), 3);
        QCOMPARE(check(graphics), Qt::PartiallyChecked);
        QCOMPARE(check(row(m, "gimp")), Qt::Checked);
        QCOMPARE(check(row(m, "krita")), Qt::Unchecked);
        m.toggle(graphics);
        QCOMPARE(picks.count(), 1);
        QCOMPARE(check(graphics), Qt::Checked);
        for (int r = 0; r < m.rowCount(graphics); ++r) {
            QCOMPARE(check(m.index(r, 0, graphics)), Qt::Checked);
        }
        m.toggle(graphics);
        QCOMPARE(picks.count(), 2);
        QCOMPARE(check(graphics), Qt::PartiallyChecked);
        QCOMPARE(check(row(m, "gimp")), Qt::Checked);
        QCOMPARE(check(row(m, "krita")), Qt::Unchecked);
        QCOMPARE(check(row(m, "inkscape")), Qt::Unchecked);

        /* The boxed groups alike; science starts ticked, the backend's
         * preselection, so ticking office ticks the whole branch. */
        const QModelIndex office = row(m, "office");
        QCOMPARE(office.data(AppTreeModel::KindRole).toString(), QStringLiteral("boxed"));
        m.toggle(office);
        QCOMPARE(check(row(m, "app.scribus")), Qt::Checked);
        QCOMPARE(check(row(m, "app.onlyoffice")), Qt::Checked);
        QCOMPARE(check(row(m, "boxed")), Qt::Checked);
        /* The branch's own box unticks everything under it. */
        m.toggle(row(m, "boxed"));
        QCOMPARE(check(row(m, "science")), Qt::Unchecked);
        QCOMPARE(check(row(m, "app.kstars")), Qt::Unchecked);
    }

    void partialGroupIsPartiallyChecked()
    {
        AppTreeModel m;
        m.load(appsDump());
        m.toggle(row(m, "lang-ja"));
        QCOMPARE(check(row(m, "lang-ja")), Qt::Unchecked);
        m.toggle(row(m, "fcitx5-hangul"));
        QCOMPARE(check(row(m, "fcitx5-hangul")), Qt::Checked);
        QCOMPARE(check(row(m, "lang-ko")), Qt::PartiallyChecked);
        QCOMPARE(check(row(m, "native")), Qt::PartiallyChecked);

        /* A port two groups share is one program, ticked in both. */
        m.toggle(row(m, "fcitx5-gtk", row(m, "lang-ko")));
        QCOMPARE(check(row(m, "fcitx5-gtk", row(m, "lang-ja"))), Qt::Checked);
        QCOMPARE(check(row(m, "lang-ja")), Qt::PartiallyChecked);
        QCOMPARE(check(row(m, "lang-ko")), Qt::PartiallyChecked);

        /* A partial group's box ticks the rest. */
        m.toggle(row(m, "lang-ko"));
        QCOMPARE(check(row(m, "lang-ko")), Qt::Checked);
        QCOMPARE(check(row(m, "noto-cjk", row(m, "lang-ja"))), Qt::Checked);
    }

    void filterKeepsParentsOfMatches()
    {
        AppTreeModel m;
        QAbstractItemModelTester tester(&m, QAbstractItemModelTester::FailureReportingMode::QtTest);
        m.load(appsDump());
        m.setFilter(QStringLiteral("KRITA"));
        QCOMPARE(m.rowCount(), 1);
        const QModelIndex native = m.index(0, 0);
        QCOMPARE(native.data(AppTreeModel::IdRole).toString(), QStringLiteral("native"));
        QCOMPARE(m.rowCount(native), 1);
        const QModelIndex graphics = m.index(0, 0, native);
        QCOMPARE(graphics.data(AppTreeModel::IdRole).toString(), QStringLiteral("graphics"));
        QCOMPARE(m.parent(graphics), native);
        QCOMPARE(m.rowCount(graphics), 1);
        QCOMPARE(m.index(0, 0, graphics).data(AppTreeModel::IdRole).toString(), QStringLiteral("krita"));

        /* By description. */
        m.setFilter(QStringLiteral("treasure"));
        QCOMPARE(m.rowCount(), 1);
        QCOMPARE(m.rowCount(row(m, "kde-games")), 1);
        QVERIFY(row(m, "kgoldrunner").isValid());
        QVERIFY(!row(m, "kpat").isValid());

        /* A boxed app by its name. */
        m.setFilter(QStringLiteral("kstars"));
        QCOMPARE(m.rowCount(), 1);
        QCOMPARE(m.index(0, 0).data(AppTreeModel::IdRole).toString(), QStringLiteral("boxed"));
        QVERIFY(row(m, "app.kstars").isValid());

        /* A group that matches keeps all its programs. */
        m.setFilter(QStringLiteral("korean"));
        QCOMPARE(m.rowCount(row(m, "lang-ko")), 3);
        QVERIFY(!row(m, "lang-ja").isValid());

        /* A tick under a filter is the program's; the group box still
         * counts the whole group once the filter is gone. */
        m.setFilter(QStringLiteral("krita"));
        m.toggle(row(m, "krita"));
        QCOMPARE(m.filter(), QStringLiteral("krita"));
        m.setFilter(QString());
        QCOMPARE(m.rowCount(), 2);
        QCOMPARE(m.rowCount(row(m, "graphics")), 3);
        QCOMPARE(check(row(m, "krita")), Qt::Checked);
        QCOMPARE(check(row(m, "graphics")), Qt::PartiallyChecked);
    }

    void filterWithNoMatchIsEmpty()
    {
        AppTreeModel m;
        m.load(appsDump());
        const QVariantMap before = m.picks();
        QSignalSpy filter(&m, &AppTreeModel::filterChanged);
        m.setFilter(QStringLiteral("no such program"));
        QCOMPARE(filter.count(), 1);
        QCOMPARE(m.rowCount(), 0);
        QVERIFY(!m.index(0, 0).isValid());
        /* Hiding rows picks and drops nothing. */
        QCOMPARE(m.picks(), before);
    }

    void lockedRowCannotBeUnticked()
    {
        AppTreeModel m;
        QAbstractItemModelTester tester(&m, QAbstractItemModelTester::FailureReportingMode::QtTest);
        m.load(appsDump());
        m.toggle(row(m, "lang-ja"));
        m.toggle(row(m, "noto-cjk-prefer-ja"));
        m.applyResolution(resolveDump());
        for (const char *group : {"lang-ja", "lang-ko"}) {
            const QModelIndex cjk = row(m, "noto-cjk", row(m, group));
            QCOMPARE(check(cjk), Qt::Checked);
            QVERIFY(cjk.data(AppTreeModel::LockedRole).toBool());
            QCOMPARE(cjk.data(AppTreeModel::NeededByRole).toStringList(), QStringList{QStringLiteral("noto-cjk-prefer-ja")});
        }
        QCOMPARE(check(row(m, "lang-ko")), Qt::PartiallyChecked);

        QSignalSpy picks(&m, &AppTreeModel::picksChanged);
        const QModelIndex cjk = row(m, "noto-cjk", row(m, "lang-ko"));
        m.toggle(cjk);
        QCOMPARE(check(cjk), Qt::Checked);
        QCOMPARE(picks.count(), 0);
        /* A lock is not a pick. */
        QCOMPARE(m.picks().value(QStringLiteral("ports")).toStringList(), QStringList{QStringLiteral("noto-cjk-prefer-ja")});
        /* A group's untick leaves a locked row ticked. */
        m.toggle(row(m, "lang-ko"));
        m.toggle(row(m, "lang-ko"));
        QCOMPARE(check(cjk), Qt::Checked);
        QCOMPARE(check(row(m, "fcitx5-hangul")), Qt::Unchecked);

        /* Unticking what needs it frees it at once, before any resolution. */
        m.toggle(row(m, "noto-cjk-prefer-ja"));
        QCOMPARE(check(cjk), Qt::Unchecked);
        QVERIFY(!cjk.data(AppTreeModel::LockedRole).toBool());
        QVERIFY(cjk.data(AppTreeModel::NeededByRole).toStringList().isEmpty());

        /* A resolution may name a group picked whole as what needs a row. */
        m.toggle(row(m, "kde-games"));
        m.applyResolution(resolveDump("resolve-group.json"));
        QCOMPARE(check(row(m, "krita")), Qt::Checked);
        QVERIFY(row(m, "krita").data(AppTreeModel::LockedRole).toBool());
        QCOMPARE(row(m, "krita").data(AppTreeModel::NeededByRole).toStringList(), QStringList{QStringLiteral("kde-games")});
        /* The group's figure is the resolution's; a member's own is not
         * known from it, and the one the system holds brings nothing. */
        QCOMPARE(row(m, "kde-games").data(AppTreeModel::ExtraCountRole).toInt(), 2);
        QCOMPARE(row(m, "kbounce").data(AppTreeModel::ExtraCountRole).toInt(), -1);
        QCOMPARE(row(m, "kgoldrunner").data(AppTreeModel::ExtraCountRole).toInt(), -1);
        QCOMPARE(row(m, "kpat").data(AppTreeModel::ExtraCountRole).toInt(), 0);
        m.toggle(row(m, "kbounce"));
        QVERIFY(row(m, "krita").data(AppTreeModel::LockedRole).toBool());
        m.toggle(row(m, "kde-games"));
        m.toggle(row(m, "kde-games"));
        QCOMPARE(check(row(m, "kde-games")), Qt::PartiallyChecked);
        QCOMPARE(check(row(m, "kbounce")), Qt::Unchecked);
        QCOMPARE(check(row(m, "krita")), Qt::Unchecked);
    }

    /* A group picked whole named as the reason: every member row's own
     * "+N" is unknown, the group's is the resolution's, and a resolution
     * naming the ports again gives each its own. */
    void resolutionNamingAGroup()
    {
        AppTreeModel m;
        m.load(appsDump());
        m.toggle(row(m, "graphics"));
        QCOMPARE(m.picks().value(QStringLiteral("groups")).toStringList(),
                 (QStringList{QStringLiteral("graphics"), QStringLiteral("lang-ja")}));
        const QJsonObject group = QJsonDocument::fromJson(R"({"source": "index", "packages": [
            {"name": "krita", "picked": true, "needed_by": [], "installed": 250000000},
            {"name": "inkscape", "picked": true, "needed_by": [], "installed": 150000000},
            {"name": "gegl", "picked": false, "needed_by": ["graphics"], "installed": 25000000},
            {"name": "babl", "picked": false, "needed_by": ["graphics"], "installed": 3000000}],
            "boxed": []})").object();
        m.applyResolution(group);
        QCOMPARE(row(m, "graphics").data(AppTreeModel::ExtraCountRole).toInt(), 2);
        QCOMPARE(row(m, "krita").data(AppTreeModel::ExtraCountRole).toInt(), -1);
        QCOMPARE(row(m, "inkscape").data(AppTreeModel::ExtraCountRole).toInt(), -1);
        QCOMPARE(row(m, "gimp").data(AppTreeModel::ExtraCountRole).toInt(), 0);
        QCOMPARE(row(m, "graphics").data(AppTreeModel::SizeRole).toLongLong(), 250000000 + 150000000);

        const QJsonObject ports = QJsonDocument::fromJson(R"({"source": "index", "packages": [
            {"name": "krita", "picked": true, "needed_by": [], "installed": 250000000},
            {"name": "inkscape", "picked": true, "needed_by": [], "installed": 150000000},
            {"name": "gegl", "picked": false, "needed_by": ["krita", "inkscape"], "installed": 25000000},
            {"name": "babl", "picked": false, "needed_by": ["krita"], "installed": 3000000}],
            "boxed": []})").object();
        m.applyResolution(ports);
        QCOMPARE(row(m, "krita").data(AppTreeModel::ExtraCountRole).toInt(), 2);
        QCOMPARE(row(m, "inkscape").data(AppTreeModel::ExtraCountRole).toInt(), 1);
        QCOMPARE(row(m, "graphics").data(AppTreeModel::ExtraCountRole).toInt(), 2);
    }

    /* A program the live system holds is installed whatever is picked: no
     * resolution lists it, so it is ticked for good, adds 0 bytes and
     * brings +0, and is never a pick. Its group's and branch's figures
     * are known once the rest are. */
    void presentProgramIsInstalled()
    {
        AppTreeModel m;
        QAbstractItemModelTester tester(&m, QAbstractItemModelTester::FailureReportingMode::QtTest);
        QVariantMap games = appsDump();
        games[QStringLiteral("native")] = QVariantList{games.value(QStringLiteral("native")).toList().at(1)};
        games.remove(QStringLiteral("groups"));
        m.load(games);
        QCOMPARE(m.rowCount(), 1);
        const QModelIndex kpat = row(m, "kpat");
        QVERIFY(kpat.data(AppTreeModel::PresentRole).toBool());
        QVERIFY(!row(m, "kbounce").data(AppTreeModel::PresentRole).toBool());
        QVERIFY(!kpat.data(AppTreeModel::LockedRole).toBool());
        QCOMPARE(check(kpat), Qt::Checked);
        QCOMPARE(kpat.data(AppTreeModel::SizeRole).toLongLong(), 0);
        QCOMPARE(kpat.data(AppTreeModel::ExtraCountRole).toInt(), 0);
        QCOMPARE(check(row(m, "kde-games")), Qt::PartiallyChecked);

        QSignalSpy picks(&m, &AppTreeModel::picksChanged);
        m.toggle(kpat);
        QCOMPARE(picks.count(), 0);
        QCOMPARE(check(kpat), Qt::Checked);
        QVERIFY(m.picks().value(QStringLiteral("groups")).toStringList().isEmpty());
        QVERIFY(m.picks().value(QStringLiteral("ports")).toStringList().isEmpty());

        /* One more program: a port, never the one the system holds. */
        m.toggle(row(m, "kbounce"));
        QCOMPARE(m.picks().value(QStringLiteral("ports")).toStringList(), QStringList{QStringLiteral("kbounce")});
        /* The rest of the group makes it whole. */
        m.toggle(row(m, "kgoldrunner"));
        QCOMPARE(check(row(m, "kde-games")), Qt::Checked);
        QCOMPARE(m.picks().value(QStringLiteral("groups")).toStringList(), QStringList{QStringLiteral("kde-games")});
        QVERIFY(m.picks().value(QStringLiteral("ports")).toStringList().isEmpty());

        m.applyResolution(resolveDump());
        QCOMPARE(kpat.data(AppTreeModel::SizeRole).toLongLong(), 0);
        QCOMPARE(kpat.data(AppTreeModel::ExtraCountRole).toInt(), 0);
        QCOMPARE(row(m, "kbounce").data(AppTreeModel::ExtraCountRole).toInt(), 1);
        QCOMPARE(row(m, "kde-games").data(AppTreeModel::SizeRole).toLongLong(), 4000000 + 6000000);
        QCOMPARE(row(m, "kde-games").data(AppTreeModel::ExtraCountRole).toInt(), 1);
        QCOMPARE(row(m, "native").data(AppTreeModel::SizeRole).toLongLong(), 4000000 + 6000000);

        /* The group's untick leaves what the system holds. */
        m.toggle(row(m, "kde-games"));
        QCOMPARE(check(row(m, "kde-games")), Qt::PartiallyChecked);
        QCOMPARE(check(kpat), Qt::Checked);
        QVERIFY(m.picks().value(QStringLiteral("groups")).toStringList().isEmpty());

        /* A group the system holds whole is ticked, brings +0 and is no
         * pick, even when the dump calls it chosen. */
        QVariantMap held = games;
        QVariantMap g = held.value(QStringLiteral("native")).toList().at(0).toMap();
        QVariantList members = g.value(QStringLiteral("members")).toList();
        for (QVariant &mv : members) {
            QVariantMap mm = mv.toMap();
            mm[QStringLiteral("present")] = true;
            mv = mm;
        }
        g[QStringLiteral("members")] = members;
        g[QStringLiteral("chosen")] = true;
        held[QStringLiteral("native")] = QVariantList{g};
        AppTreeModel h;
        h.load(held);
        QCOMPARE(check(row(h, "kde-games")), Qt::Checked);
        QCOMPARE(row(h, "kde-games").data(AppTreeModel::ExtraCountRole).toInt(), 0);
        QCOMPARE(row(h, "kde-games").data(AppTreeModel::SizeRole).toLongLong(), 0);
        QVERIFY(h.picks().value(QStringLiteral("groups")).toStringList().isEmpty());
        h.toggle(row(h, "kde-games"));
        QCOMPARE(check(row(h, "kde-games")), Qt::Checked);
        QVERIFY(h.picks().value(QStringLiteral("groups")).toStringList().isEmpty());
    }

    /* With the index in the cache the apps dump sizes every native row,
     * and the tree shows those sizes before anything is ticked: a member's
     * its own package's, a group's the dump's sum. A member the dump does
     * not size stays unknown until a resolution learns it. */
    void nativeSizesBeforeAnyPick()
    {
        AppTreeModel m;
        QVariantMap dump = appsDump();
        QVariantMap g = dump.value(QStringLiteral("native")).toList().at(1).toMap();
        QVariantList members = g.value(QStringLiteral("members")).toList();
        const qint64 sizes[] = {500000, 4000000, -1};
        for (int i = 0; i < members.size(); ++i) {
            QVariantMap mm = members.at(i).toMap();
            mm[QStringLiteral("bytes")] = sizes[i] < 0 ? QVariant::fromValue(nullptr) : QVariant(sizes[i]);
            members[i] = mm;
        }
        g[QStringLiteral("members")] = members;
        g[QStringLiteral("bytes")] = QVariant::fromValue(nullptr);
        QVariantMap sized = g;
        sized[QStringLiteral("id")] = QStringLiteral("sized");
        QVariantList two = members.mid(0, 2);
        sized[QStringLiteral("members")] = two;
        sized[QStringLiteral("bytes")] = 4000000;
        dump[QStringLiteral("native")] = QVariantList{g, sized};
        dump.remove(QStringLiteral("groups"));
        m.load(dump);

        QCOMPARE(check(row(m, "kbounce")), Qt::Unchecked);
        QCOMPARE(row(m, "kbounce").data(AppTreeModel::SizeRole).toLongLong(), 4000000);
        QCOMPARE(row(m, "kgoldrunner").data(AppTreeModel::SizeRole).toLongLong(), -1);
        QCOMPARE(row(m, "kpat").data(AppTreeModel::SizeRole).toLongLong(), 0);
        QCOMPARE(row(m, "kde-games").data(AppTreeModel::SizeRole).toLongLong(), -1);
        QCOMPARE(row(m, "sized").data(AppTreeModel::SizeRole).toLongLong(), 4000000);
    }

    void languageGroupStartsTickedWithWhy()
    {
        AppTreeModel m;
        QAbstractItemModelTester tester(&m, QAbstractItemModelTester::FailureReportingMode::QtTest);
        m.load(appsDump());
        const QModelIndex ja = row(m, "lang-ja");
        QCOMPARE(check(ja), Qt::Checked);
        QCOMPARE(ja.data(AppTreeModel::WhyRole).toString(), QStringLiteral("the Japanese keyboard"));
        QCOMPARE(check(row(m, "fcitx5-anthy")), Qt::Checked);
        QVERIFY(row(m, "lang-ko").data(AppTreeModel::WhyRole).toString().isEmpty());
        QCOMPARE(check(row(m, "fcitx5-hangul")), Qt::Unchecked);
        /* The catalogue's preselection is taken as it comes. */
        QCOMPARE(check(row(m, "science")), Qt::Checked);

        /* An untick of a group still pointed at survives the next dump. */
        m.toggle(row(m, "lang-ja"));
        m.load(appsDump());
        QCOMPARE(check(row(m, "lang-ja")), Qt::Unchecked);

        /* A Korean keyboard moves the tick. */
        QVariantMap korean = appsDump();
        QVariantList native = korean.value(QStringLiteral("native")).toList();
        QVariantMap g = native[2].toMap();
        g[QStringLiteral("why")] = QString();
        g[QStringLiteral("chosen")] = false;
        native[2] = g;
        g = native[3].toMap();
        g[QStringLiteral("why")] = QStringLiteral("the Korean keyboard");
        g[QStringLiteral("chosen")] = true;
        native[3] = g;
        korean[QStringLiteral("native")] = native;
        QSignalSpy picks(&m, &AppTreeModel::picksChanged);
        m.load(korean);
        QVERIFY(picks.count() > 0);
        QCOMPARE(check(row(m, "lang-ko")), Qt::Checked);
        QCOMPARE(row(m, "lang-ko").data(AppTreeModel::WhyRole).toString(), QStringLiteral("the Korean keyboard"));
        QCOMPARE(check(row(m, "fcitx5-anthy")), Qt::Unchecked);
        QCOMPARE(m.picks().value(QStringLiteral("groups")).toStringList(), QStringList{QStringLiteral("lang-ko")});

        /* And back: the group pointed at anew is ticked whole, the one
         * left keeps only what it shares. */
        m.load(appsDump());
        QCOMPARE(check(row(m, "lang-ja")), Qt::Checked);
        QCOMPARE(check(row(m, "fcitx5-hangul")), Qt::Unchecked);
        QCOMPARE(check(row(m, "lang-ko")), Qt::PartiallyChecked);
    }

    /* A language group ticked by hand stays whole when the group it shares
     * ports with is no longer pointed at: its id stays a pick. */
    void handPickedLanguageGroupKeepsSharedPorts()
    {
        AppTreeModel m;
        m.load(appsDump());
        m.toggle(row(m, "lang-ko"));
        QCOMPARE(check(row(m, "lang-ko")), Qt::Checked);

        QVariantMap us = appsDump();
        QVariantList native = us.value(QStringLiteral("native")).toList();
        QVariantMap g = native[2].toMap();
        g[QStringLiteral("why")] = QString();
        g[QStringLiteral("chosen")] = false;
        native[2] = g;
        us[QStringLiteral("native")] = native;
        m.load(us);
        QCOMPARE(check(row(m, "lang-ko")), Qt::Checked);
        QCOMPARE(check(row(m, "fcitx5-anthy")), Qt::Unchecked);
        QCOMPARE(check(row(m, "lang-ja")), Qt::PartiallyChecked);
        const QVariantMap p = m.picks();
        QCOMPARE(p.value(QStringLiteral("groups")).toStringList(), QStringList{QStringLiteral("lang-ko")});
        QVERIFY(p.value(QStringLiteral("ports")).toStringList().isEmpty());

        /* A port shared with a group neither whole nor pointed at goes. */
        AppTreeModel h;
        h.load(appsDump());
        h.load(us);
        QCOMPARE(check(row(h, "noto-cjk", row(h, "lang-ko"))), Qt::Unchecked);
        QCOMPARE(check(row(h, "lang-ko")), Qt::Unchecked);
        QVERIFY(h.picks().value(QStringLiteral("ports")).toStringList().isEmpty());
    }

    /* A resolution names the group picked whole in its own members'
     * `needed_by`: that locks none of them, and each can be unticked on
     * its own. */
    void groupNamedForItsOwnMembersLocksNone()
    {
        AppTreeModel m;
        m.load(appsDump());
        m.toggle(row(m, "graphics"));
        QCOMPARE(m.picks().value(QStringLiteral("groups")).toStringList(),
                 (QStringList{QStringLiteral("graphics"), QStringLiteral("lang-ja")}));
        m.applyResolution(resolveDump("resolve-graphics.json"));
        QVERIFY(!row(m, "krita").data(AppTreeModel::LockedRole).toBool());
        QVERIFY(row(m, "krita").data(AppTreeModel::NeededByRole).toStringList().isEmpty());
        QCOMPARE(row(m, "graphics").data(AppTreeModel::ExtraCountRole).toInt(), 1);

        m.toggle(row(m, "inkscape"));
        QCOMPARE(check(row(m, "inkscape")), Qt::Unchecked);
        QCOMPARE(check(row(m, "krita")), Qt::Checked);
        QCOMPARE(check(row(m, "graphics")), Qt::PartiallyChecked);
        const QVariantMap p = m.picks();
        QCOMPARE(p.value(QStringLiteral("groups")).toStringList(), QStringList{QStringLiteral("lang-ja")});
        QCOMPARE(p.value(QStringLiteral("ports")).toStringList(), QStringList{QStringLiteral("krita")});
    }

    void picksCollapseFullGroupToId()
    {
        AppTreeModel m;
        m.load(appsDump());
        m.toggle(row(m, "kde-games"));
        m.toggle(row(m, "krita"));
        m.toggle(row(m, "app.scribus"));
        /* gimp is the system's: its box does nothing. */
        m.toggle(row(m, "gimp"));
        QVariantMap p = m.picks();
        QCOMPARE(p.value(QStringLiteral("groups")).toStringList(), (QStringList{QStringLiteral("kde-games"), QStringLiteral("lang-ja")}));
        QCOMPARE(p.value(QStringLiteral("ports")).toStringList(), QStringList{QStringLiteral("krita")});
        QCOMPARE(p.value(QStringLiteral("apps")).toStringList(), (QStringList{QStringLiteral("science"), QStringLiteral("app.scribus")}));
        /* lang-ko shares two ports with lang-ja, which covers them. */
        QCOMPARE(check(row(m, "lang-ko")), Qt::PartiallyChecked);

        /* The last of a group ticked by hand makes it whole. */
        m.toggle(row(m, "inkscape"));
        p = m.picks();
        QCOMPARE(p.value(QStringLiteral("groups")).toStringList(),
                 (QStringList{QStringLiteral("graphics"), QStringLiteral("kde-games"), QStringLiteral("lang-ja")}));
        QVERIFY(p.value(QStringLiteral("ports")).toStringList().isEmpty());

        /* Nothing ticked: the three keys, empty. */
        AppTreeModel empty;
        p = empty.picks();
        QCOMPARE(p.size(), 3);
        QVERIFY(p.value(QStringLiteral("groups")).toStringList().isEmpty());
        QVERIFY(p.value(QStringLiteral("ports")).toStringList().isEmpty());
        QVERIFY(p.value(QStringLiteral("apps")).toStringList().isEmpty());
    }

    void picksRoundTripThroughAnswers()
    {
        AppTreeModel m;
        m.load(appsDump());
        m.toggle(row(m, "kde-games"));
        m.toggle(row(m, "krita"));
        m.toggle(row(m, "app.scribus"));
        Answers a;
        QSignalSpy changed(&a, &Answers::changed);
        a.setPicks(m.picks());
        QCOMPARE(changed.count(), 1);
        const auto t = parse(a.toText());
        QCOMPARE(t.value(QStringLiteral("groups")), QStringLiteral("kde-games lang-ja"));
        QCOMPARE(t.value(QStringLiteral("ports")), QStringLiteral("krita"));
        QCOMPARE(t.value(QStringLiteral("apps")), QStringLiteral("science app.scribus"));
        /* The same picks again change nothing. */
        a.setPicks(m.picks());
        QCOMPARE(changed.count(), 1);
        /* No picks: each key is `none`. */
        a.setPicks(AppTreeModel().picks());
        const auto n = parse(a.toText());
        QCOMPARE(n.value(QStringLiteral("groups")), QStringLiteral("none"));
        QCOMPARE(n.value(QStringLiteral("ports")), QStringLiteral("none"));
        QCOMPARE(n.value(QStringLiteral("apps")), QStringLiteral("none"));
    }

    /* Sizes and "+N packages" are the resolution's, and unknown, -1,
     * where it says nothing. */
    void resolutionSetsSizesAndCounts()
    {
        AppTreeModel m;
        m.load(appsDump());
        m.toggle(row(m, "lang-ja"));
        m.toggle(row(m, "kde-games"));
        m.toggle(row(m, "krita"));
        m.toggle(row(m, "noto-cjk-prefer-ja"));
        QCOMPARE(row(m, "krita").data(AppTreeModel::SizeRole).toLongLong(), -1);
        QCOMPARE(row(m, "krita").data(AppTreeModel::ExtraCountRole).toInt(), -1);
        QCOMPARE(row(m, "graphics").data(AppTreeModel::SizeRole).toLongLong(), -1);
        QCOMPARE(row(m, "office").data(AppTreeModel::SizeRole).toLongLong(), 900000000);
        QCOMPARE(row(m, "app.scribus").data(AppTreeModel::SizeRole).toLongLong(), 300000000);
        QCOMPARE(row(m, "app.scribus").data(AppTreeModel::RuntimeRole).toString(), QStringLiteral("rt-qt"));

        m.applyResolution(resolveDump());
        QCOMPARE(row(m, "krita").data(AppTreeModel::SizeRole).toLongLong(), 250000000);
        QCOMPARE(row(m, "krita").data(AppTreeModel::ExtraCountRole).toInt(), 2);
        QCOMPARE(row(m, "kbounce").data(AppTreeModel::ExtraCountRole).toInt(), 1);
        /* libkdegames, which both need, once. */
        QCOMPARE(row(m, "kde-games").data(AppTreeModel::ExtraCountRole).toInt(), 1);
        QCOMPARE(row(m, "kde-games").data(AppTreeModel::SizeRole).toLongLong(), 4000000 + 6000000);
        QCOMPARE(row(m, "noto-cjk-prefer-ja").data(AppTreeModel::ExtraCountRole).toInt(), 1);
        /* Not known is not 0. */
        QCOMPARE(row(m, "noto-cjk", row(m, "lang-ja")).data(AppTreeModel::SizeRole).toLongLong(), -1);
        QCOMPARE(row(m, "graphics").data(AppTreeModel::SizeRole).toLongLong(), -1);
        QCOMPARE(row(m, "native").data(AppTreeModel::SizeRole).toLongLong(), -1);
        QCOMPARE(row(m, "inkscape").data(AppTreeModel::ExtraCountRole).toInt(), -1);
        /* A count belongs to a ticked row only. */
        m.toggle(row(m, "krita"));
        QCOMPARE(row(m, "krita").data(AppTreeModel::ExtraCountRole).toInt(), -1);
        QCOMPARE(row(m, "krita").data(AppTreeModel::SizeRole).toLongLong(), 250000000);
    }

    /* A dump with the same rows as the last, its texts unchanged, changes
     * data and not rows, so the view keeps what it has expanded; a dump
     * with other rows starts the tree again. */
    void reloadKeepsRows()
    {
        AppTreeModel m;
        QAbstractItemModelTester tester(&m, QAbstractItemModelTester::FailureReportingMode::QtTest);
        m.load(appsDump());
        QSignalSpy reset(&m, &QAbstractItemModel::modelReset);
        QSignalSpy changed(&m, &QAbstractItemModel::dataChanged);
        QVariantMap again = appsDump();
        QVariantList native = again.value(QStringLiteral("native")).toList();
        QVariantMap g = native[3].toMap();
        g[QStringLiteral("why")] = QStringLiteral("the Korean keyboard");
        native[3] = g;
        again[QStringLiteral("native")] = native;
        m.load(again);
        QCOMPARE(reset.count(), 0);
        QVERIFY(changed.count() > 0);
        QCOMPARE(row(m, "lang-ko").data(AppTreeModel::WhyRole).toString(), QStringLiteral("the Korean keyboard"));
        QCOMPARE(check(row(m, "fcitx5-hangul")), Qt::Checked);

        QVariantMap fewer = appsDump();
        native = fewer.value(QStringLiteral("native")).toList();
        native.removeLast();
        fewer[QStringLiteral("native")] = native;
        m.load(fewer);
        QCOMPARE(reset.count(), 1);
        QVERIFY(!row(m, "lang-ko").isValid());
    }

    /* The resolve dump runs 300 ms after the last request and not before,
     * once for a burst of them, as this user with the answers on its
     * standard input. A request while one runs waits for it, and the
     * answer to picks since changed is dropped. Every change of the tree's
     * picks reaches the answers at once and asks for one. */
    void resolveIsDebounced()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const PathFront path(dir);
        Backend b(fakeKinstall(dir, "resolve.json", "1"));
        QSignalSpy resolved(&b, &Backend::resolutionChanged);
        QSignalSpy resolving(&b, &Backend::resolvingChanged);
        QVERIFY(!b.resolving());
        for (int i = 0; i < 5; ++i) {
            b.resolve();
            QTest::qWait(40);
        }
        QVERIFY(b.resolving());
        QCOMPARE(resolving.count(), 1);
        QTest::qWait(150);
        QCOMPARE(calls(dir, "resolve").size(), 0);
        QTRY_COMPARE(calls(dir, "resolve").size(), 1);
        const QStringList args{QStringLiteral("--config"), QStringLiteral("-"), QStringLiteral("--dump"), QStringLiteral("resolve"),
                               QStringLiteral("--json")};
        QCOMPARE(calls(dir, "resolve").at(0).mid(1), args);

        b.resolve();
        QTRY_VERIFY_WITH_TIMEOUT(!b.resolving(), 10000);
        QCOMPARE(calls(dir, "resolve").size(), 2);
        QCOMPARE(resolved.count(), 1);
        QCOMPARE(resolving.count(), 2);
        QCOMPARE(b.resolution().value(QStringLiteral("source")).toString(), QStringLiteral("index"));
        QCOMPARE(b.resolution().value(QStringLiteral("packages")).toList().size(), 8);

        b.appTree()->load(appsDump());
        QCOMPARE(b.answers()->property("groups").toStringList(), QStringList{QStringLiteral("lang-ja")});
        QCOMPARE(b.answers()->property("apps").toStringList(), QStringList{QStringLiteral("science")});
        b.appTree()->toggle(row(*b.appTree(), "krita"));
        QCOMPARE(b.answers()->property("ports").toStringList(), QStringList{QStringLiteral("krita")});
        QVERIFY(b.resolving());
        QTRY_COMPARE_WITH_TIMEOUT(resolved.count(), 2, 10000);
        QCOMPARE(calls(dir, "resolve").size(), 3);
        const auto in = parse(input(dir, calls(dir, "resolve").at(2)));
        QCOMPARE(in.value(QStringLiteral("groups")), QStringLiteral("lang-ja"));
        QCOMPARE(in.value(QStringLiteral("ports")), QStringLiteral("krita"));
        QCOMPARE(in.value(QStringLiteral("apps")), QStringLiteral("science"));
        /* The answer reaches the tree. */
        QCOMPARE(row(*b.appTree(), "krita").data(AppTreeModel::SizeRole).toLongLong(), 250000000);
        QCOMPARE(row(*b.appTree(), "krita").data(AppTreeModel::ExtraCountRole).toInt(), 2);
    }

    /* A kinstall with no resolve dump: the resolution is its error and
     * nothing else, so every size it would have given stays unknown, and
     * the wizard's own error line, which holds Next back, is left alone. */
    void resolveFailureIsUnknown()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const PathFront path(dir);
        Backend b(fakeKinstall(dir, nullptr));
        QSignalSpy resolved(&b, &Backend::resolutionChanged);
        b.appTree()->load(appsDump());
        b.appTree()->toggle(row(*b.appTree(), "krita"));
        QTRY_COMPARE_WITH_TIMEOUT(resolved.count(), 1, 5000);
        QVERIFY(!b.resolving());
        QCOMPARE(b.resolution().value(QStringLiteral("error")).toString(), QStringLiteral("no such dump: resolve"));
        QVERIFY(!b.resolution().contains(QStringLiteral("packages")));
        QVERIFY(b.error().isEmpty());
        QCOMPARE(row(*b.appTree(), "krita").data(AppTreeModel::SizeRole).toLongLong(), -1);
        QCOMPARE(row(*b.appTree(), "krita").data(AppTreeModel::ExtraCountRole).toInt(), -1);
    }

    /* With no package index to read, the resolution comes from the recipes
     * and gives no size: the page says so, and every size it shows, in the
     * tree, the list and the totals, reads as not known, never as 0. */
    void appsPageOfflineShowsUnknownSizes()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const PathFront path(dir);
        Backend b(fakeKinstall(dir, "resolve-graphics.json"));
        QSignalSpy apps(&b, &Backend::appsChanged);
        QSignalSpy resolved(&b, &Backend::resolutionChanged);
        b.refreshApps();
        QTRY_COMPARE_WITH_TIMEOUT(apps.count(), 2, 5000);
        b.appTree()->toggle(row(*b.appTree(), "graphics"));
        QCOMPARE(b.answers()->property("groups").toStringList(), (QStringList{QStringLiteral("graphics"), QStringLiteral("lang-ja")}));
        QTRY_COMPARE_WITH_TIMEOUT(resolved.count(), 1, 5000);

        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadAppsPage(engine, strings, dir, b, 1366, "({ binhost: true, network: false })");
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));

        QQuickItem *source = named(window, QStringLiteral("sourceNote"));
        QVERIFY(source);
        QVERIFY(source->isVisible());
        for (const char *total : {"download", "installed", "freeAfter"}) {
            QQuickItem *t = named(window, QLatin1String(total));
            QVERIFY2(t, total);
            QCOMPARE(t->property("text").toString(), QStringLiteral("unknown"));
        }
        QQuickItem *list = named(window, QStringLiteral("packages"));
        QVERIFY(list);
        QTRY_COMPARE(list->property("count").toInt(), 3);
        const QStringList texts = shownTexts(window);
        QVERIFY(texts.contains(QStringLiteral("potrace 1.16-1")));
        QVERIFY(texts.contains(QStringLiteral("needed by graphics")));
        QVERIFY(texts.contains(QStringLiteral("size unknown")));
        static const QRegularExpression zero(QStringLiteral("(^|[^0-9.,])0([.,]0+)? ?(B|KiB|MiB|GiB|kB|MB|GB)\\b"));
        for (const QString &t : texts) {
            QVERIFY2(!zero.match(t).hasMatch(), qPrintable(QStringLiteral("a size reads as nothing: %1").arg(t)));
        }
        QQuickItem *graphics = named(window, QStringLiteral("row:native:graphics"));
        QVERIFY(graphics);
        QObject *a = accessible(graphics);
        QVERIFY(a);
        QCOMPARE(a->property("name").toString(), QStringLiteral("Graphics, photos and 3D, group, ticked, 1 more package, size unknown, collapsed"));
    }

    /* A pick the release's solver refused is named in the panel with the
     * solver's reason, apart from what will be installed, and is neither a
     * package nor "nothing beyond the base system". */
    void appsPanelNamesRefusedPicks()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const PathFront path(dir);
        Backend b(fakeKinstall(dir, "resolve.json"));
        QSignalSpy apps(&b, &Backend::appsChanged);
        QSignalSpy resolved(&b, &Backend::resolutionChanged);
        b.refreshApps();
        QTRY_COMPARE_WITH_TIMEOUT(apps.count(), 2, 5000);
        b.appTree()->toggle(row(*b.appTree(), "inkscape"));
        QTRY_VERIFY_WITH_TIMEOUT(resolved.count() > 0 && !b.resolving(), 5000);

        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadAppsPage(engine, strings, dir, b, 1366, "({ binhost: true })");
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));

        QQuickItem *heading = named(window, QStringLiteral("refusedHeading"));
        QVERIFY(heading);
        QTRY_VERIFY(heading->isVisible());
        QQuickItem *ink = named(window, QStringLiteral("refused:inkscape"));
        QVERIFY(ink);
        QObject *a = accessible(ink);
        QVERIFY(a);
        QVERIFY2(a->property("name").toString().startsWith(QStringLiteral("inkscape, not installed now: kdos update: 1 package needs a source build")),
                 qPrintable(a->property("name").toString()));
        const QStringList texts = shownTexts(window);
        QVERIFY(texts.contains(QStringLiteral("The install warns about each and records it for kdos update install --pending.")));
        QVERIFY(!texts.contains(QStringLiteral("Nothing beyond the base system.")));
    }

    /* The note on how boxed applications arrive follows the ticks as they
     * stand, not the apps dump the page was entered with: the fixture's
     * dump says `pending` throughout, as one read before the ticks would. */
    void appsPageBoxedNoteFollowsTicks()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const PathFront path(dir);
        Backend b(fakeKinstall(dir, "resolve-graphics.json"));
        QSignalSpy apps(&b, &Backend::appsChanged);
        b.refreshApps();
        QTRY_COMPARE_WITH_TIMEOUT(apps.count(), 2, 5000);
        QCOMPARE(b.apps().value(QStringLiteral("route")).toString(), QStringLiteral("pending"));

        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadAppsPage(engine, strings, dir, b, 1366, "({ binhost: true })");
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QQuickItem *note = named(window, QStringLiteral("boxedNote"));
        QVERIFY(note);
        QVERIFY(note->isVisible());
        const QString recorded = QStringLiteral("Boxed applications are recorded on the new disk");
        const QString none = QStringLiteral("No boxed application is chosen; Discover installs applications later.");

        QCOMPARE(b.answers()->property("apps").toStringList(), QStringList{QStringLiteral("science")});
        QVERIFY(note->property("text").toString().startsWith(recorded));
        b.appTree()->toggle(row(*b.appTree(), "science"));
        QVERIFY(b.answers()->property("apps").toStringList().isEmpty());
        QCOMPARE(note->property("text").toString(), none);
        b.appTree()->toggle(row(*b.appTree(), "app.scribus"));
        QCOMPARE(b.answers()->property("apps").toStringList(), QStringList{QStringLiteral("app.scribus")});
        QVERIFY(note->property("text").toString().startsWith(recorded));
    }

    /* The Summary from the source tree under a stand-in Backend whose plan
     * is `plan` and whose apps dump is the fixture's. */
    static QWindow *loadSummaryPage(QQmlApplicationEngine &engine, PageStrings &strings, const QTemporaryDir &dir, const QByteArray &plan)
    {
        const QString mod = dir.filePath(QStringLiteral("org/kdos/installer"));
        if (!QDir().mkpath(mod)) {
            qFatal("cannot make %s", qPrintable(mod));
        }
        const QString src = QStringLiteral(FIXTURES_DIR "/../../qml/");
        for (const char *f : {"WizardPage.qml", "SummaryPage.qml", "Readout.qml", "StepMark.qml"}) {
            if (!QFile::copy(src + QLatin1String(f), mod + QLatin1Char('/') + QLatin1String(f))) {
                qFatal("cannot copy %s", f);
            }
        }
        write(mod + QStringLiteral("/qmldir"),
              "module org.kdos.installer\n"
              "WizardPage 1.0 WizardPage.qml\n"
              "SummaryPage 1.0 SummaryPage.qml\n"
              "Readout 1.0 Readout.qml\n"
              "StepMark 1.0 StepMark.qml\n"
              "singleton Backend 1.0 Backend.qml\n");
        write(mod + QStringLiteral("/Backend.qml"),
              "pragma Singleton\n"
              "import QtQuick\n"
              "QtObject {\n"
              "    readonly property var plan: "
                  + plan
                  + "\n"
                    "    readonly property var answers: ({ disk: \"/dev/vda\" })\n"
                    "    readonly property var apps: ("
                  + fixture("apps.json").trimmed()
                  + ")\n"
                    "    readonly property var probe: ({})\n"
                    "    readonly property bool busy: false\n"
                    "    readonly property QtObject keyboards: QtObject {\n"
                    "        function description(l) { return l; }\n"
                    "        function variantDescription(l, v) { return v; }\n"
                    "    }\n"
                    "    function refreshPlan() {}\n"
                    "    function diskName(d) { return d; }\n"
                    "    function diskErased(d) { return \"\"; }\n"
                    "    function partitionName(p) { return p; }\n"
                    "    function planSwapText(p) { return \"\"; }\n"
                    "    function accentLabel(n) { return n; }\n"
                    "    function deskTitle(n) { return n; }\n"
                    "    function formatSize(b) { return Math.round(b / 1000000) + \" MB\"; }\n"
                    "}\n");
        write(dir.filePath(QStringLiteral("main.qml")),
              "import QtQuick\n"
              "import QtQuick.Window\n"
              "import org.kde.kirigami as Kirigami\n"
              "import org.kdos.installer\n"
              "Window {\n"
              "    width: Kirigami.Units.gridUnit * 58\n"
              "    height: 752\n"
              "    visible: true\n"
              "    SummaryPage { anchors.fill: parent }\n"
              "}\n");
        engine.rootContext()->setContextObject(&strings);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        if (engine.rootObjects().size() != 1) {
            return nullptr;
        }
        return qobject_cast<QWindow *>(engine.rootObjects().constFirst());
    }

    /* The Summary names every pick the plan carries: a port picked alone
     * with no native group is a KDOS application, and a boxed application
     * picked alone is named and counted as one application, not a group. */
    void summaryNamesSinglePicks()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadSummaryPage(engine, strings, dir,
                                          "({ disk: \"/dev/vda\", plan: \"wipe\", groups: [], ports: [\"krita\"],"
                                          " apps: [{ id: \"science\", apps: 2, bytes: 400000000 },"
                                          " { id: \"app.scribus\", apps: 1, bytes: 300000000 }],"
                                          " apps_bytes: 700000000, apps_count: 2,"
                                          " binhost: true, network: true, medium: false, steps: [] })");
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        const QStringList texts = shownTexts(window);
        QVERIFY2(texts.contains(QStringLiteral("krita — downloaded during the install")), qPrintable(texts.join(QLatin1Char('|'))));
        QVERIFY2(texts.contains(QStringLiteral("Science, maps and engineering, Scribus — 2 applications, about 700 MB, recorded; "
                                               "the first login offers to build them")),
                 qPrintable(texts.join(QLatin1Char('|'))));
    }

    void streamSuccess()
    {
        EventStream s;
        QSignalSpy done(&s, &EventStream::finished);
        const QByteArray bytes = fixture("success.jsonl");
        /* In pieces that cut lines, as a pipe delivers them. */
        for (qsizetype i = 0; i < bytes.size(); i += 7) {
            QVERIFY(s.feed(bytes.mid(i, 7)));
        }
        QCOMPARE(done.count(), 1);
        QCOMPARE(s.status(), 0);
        QCOMPARE(s.rowCount(), 5);
        for (int i = 0; i < s.rowCount(); i++) {
            const QString st = s.data(s.index(i), EventStream::StateRole).toString();
            QVERIFY2(st == (i == 3 ? QLatin1String("skipped") : QLatin1String("done")), qPrintable(st));
        }
        QCOMPARE(s.warnings().size(), 1);
        QCOMPARE(s.log()->all().count(QStringLiteral("$ sfdisk --wipe always /dev/vda")), 1);
        QCOMPARE(s.overall(), 1.0);
        QVERIFY(s.failure().isEmpty());
        s.close(0);
        QCOMPARE(done.count(), 1);
    }

    void streamWeights()
    {
        /* Weights in tenths of a second as kinstall writes them: Prepare
         * 0.3 s and Finish 0.3 s against a 54 s copy, and the skipped slot
         * B's 26 s counts for nothing. Half way through the copy the bar is
         * at (3 + 270) / 546 = 0.5, where counting steps would put it at
         * 1.5 / 3, and at Finish it is at 543 / 546. */
        EventStream s;
        QVERIFY(s.feed(QByteArrayLiteral(
            "{\"t\":\"plan\",\"steps\":["
            "{\"index\":0,\"title\":\"Prepare\",\"detail\":\"\",\"state\":\"pending\",\"weight\":3},"
            "{\"index\":1,\"title\":\"Copy system\",\"detail\":\"\",\"state\":\"pending\",\"weight\":540},"
            "{\"index\":2,\"title\":\"Slot B\",\"detail\":\"\",\"state\":\"skipped\",\"weight\":260},"
            "{\"index\":3,\"title\":\"Finish\",\"detail\":\"\",\"state\":\"pending\",\"weight\":3}]}\n"
            "{\"t\":\"S\",\"step\":0,\"title\":\"Prepare\"}\n"
            "{\"t\":\"S\",\"step\":1,\"title\":\"Copy system\"}\n")));
        QCOMPARE(s.overall(), 3.0 / 546);
        QVERIFY(s.feed(QByteArrayLiteral("{\"t\":\"P\",\"step\":1,\"frac\":0.5}\n")));
        QCOMPARE(s.overall(), 0.5);
        QVERIFY(s.feed(QByteArrayLiteral("{\"t\":\"S\",\"step\":3,\"title\":\"Finish\"}\n")));
        QCOMPARE(s.overall(), 543.0 / 546);

        /* A plan line with no weights, as an older kinstall writes it,
         * counts every step as 1. */
        EventStream u;
        QVERIFY(u.feed(fixture("success.jsonl").left(fixture("success.jsonl").indexOf('\n') + 1)));
        QVERIFY(u.feed(QByteArrayLiteral("{\"t\":\"S\",\"step\":2,\"title\":\"Copy system\"}\n"
                                         "{\"t\":\"P\",\"step\":2,\"frac\":0.5}\n")));
        QCOMPARE(u.overall(), 0.5 / 4);
    }

    void streamRefused()
    {
        EventStream s;
        QVERIFY(s.feed(fixture("refused-answers.jsonl")));
        QCOMPARE(s.status(), 2);
        QVERIFY(s.failure().contains(QLatin1String("encrypted root")));

        EventStream r;
        QVERIFY(r.feed(fixture("refused-not-root.jsonl")));
        QCOMPARE(r.status(), 1);
        QVERIFY(r.failure().contains(QLatin1String("root")));
        QCOMPARE(r.data(r.index(0), EventStream::StateRole).toString(), QStringLiteral("failed"));
    }

    void streamRefusedPermission()
    {
        /* pkexec's 127 is "not authorised" as well as its 126 "dismissed";
         * before any event both are a refusal, never a missing kinstall. */
        for (int code : {126, 127}) {
            EventStream s;
            QSignalSpy done(&s, &EventStream::finished);
            s.close(code);
            QCOMPARE(done.count(), 1);
            QVERIFY(!s.started());
            QCOMPARE(s.failure(), QStringLiteral("Permission to install was not given."));
        }
        EventStream f;
        f.fail(QStringLiteral("kinstall is not installed"));
        QCOMPARE(f.status(), 1);
        QVERIFY(!f.started());
        QCOMPARE(f.failure(), QStringLiteral("kinstall is not installed"));
    }

    void streamDied()
    {
        EventStream s;
        const QByteArray bytes = fixture("success.jsonl");
        /* The plan line and part of the next: kinstall had started. */
        QVERIFY(s.feed(bytes.left(bytes.indexOf('\n') + 20)));
        QCOMPARE(s.status(), -1);
        QVERIFY(s.started());
        s.close(126);
        QCOMPARE(s.status(), 126);
        QVERIFY(s.failure().contains(QLatin1String("stopped unexpectedly")));
        QVERIFY(!s.feed(QByteArrayLiteral("not json\n")));
    }

    /* Each event's line in the console, of its kind: a command and what it
     * printed, a run of notes as its last, a warning sent twice once, a
     * skipped step by the plan's title, the failure; and only a step begun,
     * a warning and the failure announced. */
    void logModelKindsFromEvents()
    {
        EventStream s;
        LogModel *log = s.log();
        QAbstractItemModelTester tester(log, QAbstractItemModelTester::FailureReportingMode::QtTest);
        QSignalSpy spoken(log, &LogModel::announce);
        QVERIFY(s.feed(QByteArrayLiteral(
            "{\"t\":\"plan\",\"steps\":["
            "{\"index\":0,\"title\":\"Partition\",\"detail\":\"\",\"state\":\"pending\"},"
            "{\"index\":1,\"title\":\"Slot B\",\"detail\":\"\",\"state\":\"pending\"}]}\n"
            "{\"t\":\"S\",\"step\":0,\"title\":\"Partition\"}\n"
            "{\"t\":\"L\",\"text\":\"$ sfdisk --wipe always /dev/vda\"}\n"
            "{\"t\":\"L\",\"text\":\"Checking that no-one is using this disk right now ... OK\"}\n"
            "{\"t\":\"N\",\"step\":0,\"text\":\"1%\"}\n"
            "{\"t\":\"N\",\"step\":0,\"text\":\"50%\"}\n"
            "{\"t\":\"L\",\"text\":\"$ sync\"}\n"
            "{\"t\":\"N\",\"step\":0,\"text\":\"100%\"}\n"
            "{\"t\":\"W\",\"text\":\"no BIOS boot code\"}\n"
            "{\"t\":\"W\",\"text\":\"no BIOS boot code\"}\n"
            "{\"t\":\"K\",\"step\":1}\n"
            "{\"t\":\"F\",\"step\":0,\"text\":\"sfdisk failed\"}\n"
            "{\"t\":\"exit\",\"status\":1}\n")));
        const QList<QPair<QString, QString>> want = {
            {QStringLiteral("step"), QStringLiteral("==> Partition")},
            {QStringLiteral("cmd"), QStringLiteral("$ sfdisk --wipe always /dev/vda")},
            {QStringLiteral("out"), QStringLiteral("Checking that no-one is using this disk right now ... OK")},
            {QStringLiteral("note"), QStringLiteral("50%")},
            {QStringLiteral("cmd"), QStringLiteral("$ sync")},
            {QStringLiteral("note"), QStringLiteral("100%")},
            {QStringLiteral("warn"), QStringLiteral("warning: no BIOS boot code")},
            {QStringLiteral("step"), QStringLiteral("==> Slot B: skipped")},
            {QStringLiteral("fail"), QStringLiteral("failed: sfdisk failed")},
        };
        QCOMPARE(log->rowCount(), int(want.size()));
        QCOMPARE(log->property("count").toInt(), int(want.size()));
        QStringList texts;
        for (int i = 0; i < log->rowCount(); i++) {
            const QModelIndex at = log->index(i);
            QCOMPARE(log->data(at, LogModel::KindRole).toString(), want.at(i).first);
            QCOMPARE(log->data(at, LogModel::TextRole).toString(), want.at(i).second);
            texts << want.at(i).second;
        }
        QCOMPARE(log->all(), texts);
        QCOMPARE(log->roleNames().value(LogModel::TextRole), QByteArray("line"));
        QCOMPARE(log->roleNames().value(LogModel::KindRole), QByteArray("kind"));

        QCOMPARE(spoken.count(), 3);
        QCOMPARE(spoken.at(0), (QVariantList{QStringLiteral("step"), QStringLiteral("Partition")}));
        QCOMPARE(spoken.at(1), (QVariantList{QStringLiteral("warn"), QStringLiteral("no BIOS boot code")}));
        QCOMPARE(spoken.at(2), (QVariantList{QStringLiteral("fail"), QStringLiteral("sfdisk failed")}));

        s.reset();
        QCOMPARE(log->rowCount(), 0);
        QVERIFY(log->all().isEmpty());
    }

    /* The Packs step's notes restate the line `kdos update install` just
     * printed, the group's id before it: in the console and the saved log
     * each is one row, the line's. A note that says something new is kept. */
    void logModelNoteRestatingLineIsOneRow()
    {
        EventStream s;
        LogModel *log = s.log();
        QVERIFY(s.feed(QByteArrayLiteral(
            "{\"t\":\"plan\",\"steps\":[{\"index\":0,\"title\":\"Packs\",\"detail\":\"\",\"state\":\"pending\"}]}\n"
            "{\"t\":\"S\",\"step\":0,\"title\":\"Packs\"}\n"
            "{\"t\":\"L\",\"text\":\"$ kdos update install --prebuilt kde-games\"}\n"
            "{\"t\":\"L\",\"text\":\"==> kde-games: kpat (1 of 2)\"}\n"
            "{\"t\":\"N\",\"step\":0,\"text\":\"kde-games: kpat (1 of 2)\"}\n"
            "{\"t\":\"L\",\"text\":\"==> downloading kpat-26.12.0-1.tar.xz (1.3M)\"}\n"
            "{\"t\":\"N\",\"step\":0,\"text\":\"kde-games: downloading kpat-26.12.0-1.tar.xz (1.3M)\"}\n"
            "{\"t\":\"L\",\"text\":\"==> downloading bovo-26.12.0-1.tar.xz (187K)\"}\n"
            "{\"t\":\"N\",\"step\":0,\"text\":\"kde-games: downloading bovo-26.12.0-1.tar.xz (187K)\"}\n"
            "{\"t\":\"N\",\"step\":0,\"text\":\"kde-games: 2 of 2\"}\n"
            "{\"t\":\"exit\",\"status\":0}\n")));
        QCOMPARE(log->all(),
                 (QStringList{
                     QStringLiteral("==> Packs"),
                     QStringLiteral("$ kdos update install --prebuilt kde-games"),
                     QStringLiteral("==> kde-games: kpat (1 of 2)"),
                     QStringLiteral("==> downloading kpat-26.12.0-1.tar.xz (1.3M)"),
                     QStringLiteral("==> downloading bovo-26.12.0-1.tar.xz (187K)"),
                     QStringLiteral("kde-games: 2 of 2"),
                 }));
    }

    /* A hundred thousand lines, as a copy that cannot read a tree of files
     * sends them: the view is offered the newest DisplayCap, the saved log
     * keeps every one, and reading them stays quick. */
    void logModelCapsDisplayKeepsAll()
    {
        constexpr int lines = 100000;
        EventStream s;
        LogModel *log = s.log();
        QSignalSpy inserted(log, &QAbstractItemModel::rowsInserted);
        QSignalSpy removed(log, &QAbstractItemModel::rowsRemoved);
        QByteArray bytes;
        for (int i = 0; i < lines; i++) {
            bytes += "{\"t\":\"L\",\"text\":\"rsync: line " + QByteArray::number(i) + "\"}\n";
        }
        QElapsedTimer clock;
        clock.start();
        for (qsizetype i = 0; i < bytes.size(); i += 65536) {
            QVERIFY(s.feed(bytes.mid(i, 65536)));
        }
        QVERIFY2(clock.elapsed() < 5000, qPrintable(QStringLiteral("%1 ms for %2 lines").arg(clock.elapsed()).arg(lines)));

        QCOMPARE(log->rowCount(), LogModel::DisplayCap);
        QCOMPARE(log->property("total").toInt(), lines);
        QCOMPARE(log->data(log->index(0), LogModel::TextRole).toString(), QStringLiteral("rsync: line %1").arg(lines - LogModel::DisplayCap));
        QCOMPARE(log->data(log->index(LogModel::DisplayCap - 1), LogModel::TextRole).toString(), QStringLiteral("rsync: line %1").arg(lines - 1));
        const QStringList all = log->all();
        QCOMPARE(all.size(), lines);
        QCOMPARE(all.first(), QStringLiteral("rsync: line 0"));
        QCOMPARE(all.last(), QStringLiteral("rsync: line %1").arg(lines - 1));
        /* The rows a view was told of add up to the rows offered. */
        int net = 0;
        for (const auto &a : inserted) {
            net += a.at(2).toInt() - a.at(1).toInt() + 1;
        }
        for (const auto &a : removed) {
            net -= a.at(2).toInt() - a.at(1).toInt() + 1;
        }
        QCOMPARE(net, LogModel::DisplayCap);
    }

    /* Save Log writes every line, the ones past the display cap included,
     * and refuses a URL that is not a local file or a file it cannot make,
     * saying why. */
    void saveLogWritesEveryLine()
    {
        Backend b;
        QByteArray bytes;
        const int lines = LogModel::DisplayCap + 500;
        for (int i = 0; i < lines; i++) {
            bytes += "{\"t\":\"L\",\"text\":\"line " + QByteArray::number(i) + " — é\"}\n";
        }
        bytes += "{\"t\":\"W\",\"text\":\"no network\"}\n";
        QVERIFY(b.events()->feed(bytes));
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("kinstall.log"));
        write(path, "an older log\n");
        QVERIFY(b.saveLog(QUrl::fromLocalFile(path)));
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray text = f.readAll();
        QVERIFY(text.endsWith('\n'));
        const QStringList saved = QString::fromUtf8(text).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        QCOMPARE(saved.size(), lines + 1);
        QCOMPARE(saved, b.events()->log()->all());
        QCOMPARE(saved.first(), QStringLiteral("line 0 — é"));
        QCOMPARE(saved.last(), QStringLiteral("warning: no network"));

        QVERIFY(b.error().isEmpty());
        QVERIFY(!b.saveLog(QUrl(QStringLiteral("https://example.org/kinstall.log"))));
        QVERIFY(!b.error().isEmpty());
        QVERIFY(!b.saveLog(QUrl::fromLocalFile(dir.filePath(QStringLiteral("absent/kinstall.log")))));
        QVERIFY(b.error().contains(QLatin1String("absent/kinstall.log")));

        /* A save that works after one that failed takes the failure's
         * message away. */
        QSignalSpy changed(&b, &Backend::errorChanged);
        QVERIFY(b.saveLog(QUrl::fromLocalFile(path)));
        QVERIFY(b.error().isEmpty());
        QCOMPARE(changed.count(), 1);
    }

    /* A failure leaves the console as it was, its reason the last line: a
     * backend that died mid-copy under the lines it last sent, a refusal
     * under the note of the check that refused, a refused permission
     * alone. */
    void failureKeepsLastLines()
    {
        EventStream s;
        const QByteArray plan = fixture("success.jsonl");
        QVERIFY(s.feed(plan.left(plan.indexOf('\n') + 1)));
        QVERIFY(s.feed(QByteArrayLiteral("{\"t\":\"S\",\"step\":2,\"title\":\"Copy system\"}\n")));
        for (int i = 0; i < 50; i++) {
            QVERIFY(s.feed("{\"t\":\"L\",\"text\":\"rsync: line " + QByteArray::number(i) + "\"}\n"));
        }
        QSignalSpy spoken(s.log(), &LogModel::announce);
        s.close(139);
        LogModel *log = s.log();
        QCOMPARE(log->rowCount(), 52);
        QCOMPARE(log->data(log->index(0), LogModel::TextRole).toString(), QStringLiteral("==> Copy system"));
        QCOMPARE(log->data(log->index(50), LogModel::TextRole).toString(), QStringLiteral("rsync: line 49"));
        QCOMPARE(log->data(log->index(51), LogModel::KindRole).toString(), QStringLiteral("fail"));
        QCOMPARE(log->data(log->index(51), LogModel::TextRole).toString(),
                 QStringLiteral("failed: The installer's backend stopped unexpectedly (status 139)."));
        QCOMPARE(spoken.count(), 1);
        /* Closed again, as the process's end follows its pipe's, it says it
         * once. */
        s.close(139);
        QCOMPARE(log->rowCount(), 52);

        EventStream r;
        QVERIFY(r.feed(fixture("refused-not-root.jsonl")));
        const QStringList all = r.log()->all();
        QCOMPARE(all.first(), QStringLiteral("DRY RUN — nothing is written to any disk"));
        QCOMPARE(all.mid(all.size() - 2),
                 (QStringList{QStringLiteral("checking the target"), QStringLiteral("failed: kinstall must run as root")}));
        r.close(1);
        QCOMPARE(r.log()->all(), all);

        EventStream p;
        p.close(126);
        QCOMPARE(p.log()->all(), QStringList{QStringLiteral("failed: Permission to install was not given.")});
    }

    /* The Install page with a running install: the console beside the
     * steps at the default width and under them on a narrow page; it keeps
     * to the newest line, stops when the reader goes up (Home), and Follow
     * brings it back; Maximise gives it the page; the stream is static text
     * whose lines are never announced, and a warning is; after the backend
     * dies the console still ends at the failure. */
    void installPageConsole_data()
    {
        QTest::addColumn<int>("units");
        QTest::addColumn<bool>("split");
        QTest::newRow("default width") << 47 << true;
        QTest::newRow("narrowest window") << 29 << false;
    }

    void installPageConsole()
    {
        QFETCH(int, units);
        QFETCH(bool, split);

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeInstallPage(dir, units);

        EventStream stream;
        QQmlApplicationEngine engine;
        PageStrings strings;
        engine.rootContext()->setContextObject(&strings);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        window->setProperty("stream", QVariant::fromValue<QObject *>(&stream));
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));

        const qreal unit = window->property("gridUnit").toReal();
        QVERIFY(unit > 0);
        QObject *console = window->findChild<QObject *>(QStringLiteral("console"));
        QObject *lines = window->findChild<QObject *>(QStringLiteral("lines"));
        QObject *follow = window->findChild<QObject *>(QStringLiteral("follow"));
        QObject *maximise = window->findChild<QObject *>(QStringLiteral("maximise"));
        QVERIFY(console && lines && follow && maximise);
        const auto pos = [window](const char *fn, QObject *o) {
            QVariant v;
            if (!QMetaObject::invokeMethod(window, fn, Q_RETURN_ARG(QVariant, v), Q_ARG(QVariant, QVariant::fromValue(o)))) {
                qFatal("%s failed", fn);
            }
            return v.toReal();
        };

        const QByteArray plan = fixture("success.jsonl");
        QVERIFY(stream.feed(plan.left(plan.indexOf('\n') + 1)));
        QVERIFY(stream.feed(QByteArrayLiteral("{\"t\":\"S\",\"step\":2,\"title\":\"Copy system\"}\n")));
        QTRY_VERIFY(console->property("lastSpoken").toReal() > 0);
        const qreal spokenStep = console->property("lastSpoken").toReal();
        for (int i = 0; i < 300; i++) {
            QVERIFY(stream.feed("{\"t\":\"L\",\"text\":\"rsync: line " + QByteArray::number(i) + "\"}\n"));
        }
        QTRY_VERIFY(lines->property("atYEnd").toBool());
        QVERIFY(console->property("follow").toBool());
        QVERIFY(!follow->property("enabled").toBool());
        QCOMPARE(console->property("lastSpoken").toReal(), spokenStep);
        QCOMPARE(console->property("pending").toList().size(), 0);

        /* Beside the steps, or under them. */
        QObject *pageItem = window->property("page").value<QObject *>();
        QVERIFY(pageItem);
        QCOMPARE(pageItem->property("split").toBool(), split);
        if (split) {
            QVERIFY(pos("leftOf", console) > 8 * unit);
        } else {
            QVERIFY(pos("topOf", console) > 0);
            QCOMPARE(pos("leftOf", console), pos("leftOf", pageItem));
        }

        /* The view is a named panel that says its keys, and its lines are
         * static text that is not live. */
        QObject *a = accessible(lines);
        QVERIFY(a);
        QCOMPARE(a->property("role").toInt(), int(QAccessible::Grouping));
        QCOMPARE(a->property("name").toString(), QStringLiteral("Install console"));
        QVERIFY(a->property("description").toString().contains(QStringLiteral("Page Up")));
        const int last = lines->property("count").toInt() - 1;
        QTRY_VERIFY(rowItem(lines, last));
        QObject *line = accessible(rowItem(lines, last));
        QVERIFY(line);
        QCOMPARE(line->property("role").toInt(), int(QAccessible::StaticText));

        /* Tab from Save Log reaches the view itself, and the focus event a
         * screen reader follows names it: a row holding the focus would be
         * the one told of, and the reader would hear nothing. */
        {
            QObject *save = window->findChild<QObject *>(QStringLiteral("save"));
            QVERIFY(save);
            QVERIFY(QMetaObject::invokeMethod(save, "forceActiveFocus"));
            QTRY_VERIFY(save->property("activeFocus").toBool());
            A11yCapture told;
            QTest::keyClick(window, Qt::Key_Tab);
            QTRY_VERIFY(lines->property("activeFocus").toBool());
            QVERIFY2(!told.focused.isEmpty(), "Tab onto the console sent no focus event");
            QCOMPARE(told.focused.constLast().data(), lines);
            QCOMPARE(window->property("activeFocusItem").value<QObject *>(), lines);
        }

        /* Home: the reader goes up, and new lines leave the view there. */
        QVERIFY(QMetaObject::invokeMethod(lines, "forceActiveFocus"));
        QTest::keyClick(window, Qt::Key_Home);
        QVERIFY(!console->property("follow").toBool());
        QVERIFY(lines->property("atYBeginning").toBool());
        for (int i = 300; i < 400; i++) {
            QVERIFY(stream.feed("{\"t\":\"L\",\"text\":\"rsync: line " + QByteArray::number(i) + "\"}\n"));
        }
        QTest::qWait(50);
        QVERIFY(lines->property("atYBeginning").toBool());
        QVERIFY(follow->property("enabled").toBool());

        /* Follow, by the keyboard: back to the newest line, and on. */
        QVERIFY(QMetaObject::invokeMethod(follow, "forceActiveFocus"));
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(console->property("follow").toBool());
        QTRY_VERIFY(lines->property("atYEnd").toBool());
        QVERIFY(stream.feed(QByteArrayLiteral("{\"t\":\"L\",\"text\":\"rsync: one more\"}\n")));
        QTRY_VERIFY(lines->property("atYEnd").toBool());

        /* A warning is announced. */
        QVERIFY(stream.feed(QByteArrayLiteral("{\"t\":\"W\",\"text\":\"no BIOS boot code\"}\n")));
        QTRY_VERIFY_WITH_TIMEOUT(console->property("lastSpoken").toReal() > spokenStep, 3000);

        /* Maximised, the console has the page's width and the steps go. */
        QVERIFY(QMetaObject::invokeMethod(maximise, "forceActiveFocus"));
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(console->property("maximised").toBool());
        QTRY_COMPARE(pos("leftOf", console), pos("leftOf", pageItem));
        QTRY_VERIFY(console->property("width").toReal() > pageItem->property("availableWidth").toReal() - 2 * unit);
        QTRY_VERIFY(lines->property("atYEnd").toBool());

        /* The backend dies: the console keeps every line, ends at the
         * failure, and is still at its end. */
        stream.close(139);
        const int rows = stream.log()->rowCount();
        QCOMPARE(stream.log()->data(stream.log()->index(rows - 1), LogModel::KindRole).toString(), QStringLiteral("fail"));
        QCOMPARE(lines->property("count").toInt(), rows);
        QTRY_VERIFY(lines->property("atYEnd").toBool());
    }

    /* Past the display cap, where every line is one row out at the top and
     * one in at the bottom and the row count stands still, the console
     * still keeps to the newest line, with rows that wrap at the page's
     * default width. atYEnd is no evidence here: it holds while the view
     * shows rows far above the last, so the last row itself is looked for. */
    void installPageConsolePastCap()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeInstallPage(dir, 47);

        EventStream stream;
        QQmlApplicationEngine engine;
        PageStrings strings;
        engine.rootContext()->setContextObject(&strings);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        window->setProperty("stream", QVariant::fromValue<QObject *>(&stream));
        QVERIFY(QTest::qWaitForWindowExposed(window));

        QObject *console = window->findChild<QObject *>(QStringLiteral("console"));
        QObject *lines = window->findChild<QObject *>(QStringLiteral("lines"));
        QVERIFY(console && lines);
        const auto shown = [window, lines]() {
            bool v = false;
            QVariant r;
            if (QMetaObject::invokeMethod(window, "lastRowShown", Q_RETURN_ARG(QVariant, r), Q_ARG(QVariant, QVariant::fromValue(lines)))) {
                v = r.toBool();
            }
            return v;
        };
        const auto lastText = [window, lines]() {
            QVariant r;
            QMetaObject::invokeMethod(window, "lastRowText", Q_RETURN_ARG(QVariant, r), Q_ARG(QVariant, QVariant::fromValue(lines)));
            return r.toString();
        };
        /* rsync's line for a file it could not read: longer than the
         * console is wide, so each row wraps. */
        const auto unreadable = [](int i) {
            return "{\"t\":\"L\",\"text\":\"rsync: [sender] send_files failed to open \\\"/usr/share/very/long/path/of/a/file/rsync/could/not/read/"
                   "because/it/vanished/or/was/unreadable/while/the/copy/ran/"
                + QByteArray::number(i) + "\\\": Permission denied (13)\"}\n";
        };

        const QByteArray plan = fixture("success.jsonl");
        QVERIFY(stream.feed(plan.left(plan.indexOf('\n') + 1)));
        QVERIFY(stream.feed(QByteArrayLiteral("{\"t\":\"S\",\"step\":2,\"title\":\"Copy system\"}\n")));
        const int lead = stream.log()->total();
        int fed = 0;
        for (; lead + fed < LogModel::DisplayCap - 20; fed++) {
            QVERIFY(stream.feed(unreadable(fed)));
        }
        QTRY_VERIFY(shown());
        QVERIFY(lastText().endsWith(QStringLiteral("/%1\": Permission denied (13)").arg(fed - 1)));

        /* Across the cap and past it, a line at a time. */
        for (const int end = fed + 60; fed < end; fed++) {
            QVERIFY(stream.feed(unreadable(fed)));
            QTest::qWait(20);
        }
        QCOMPARE(stream.log()->rowCount(), LogModel::DisplayCap);
        QVERIFY(console->property("follow").toBool());
        QTRY_VERIFY(shown());
        QVERIFY(lastText().endsWith(QStringLiteral("/%1\": Permission denied (13)").arg(fed - 1)));
    }

    /* An install run again after a failure, the console last left away
     * from its end (Home): the cleared log starts it following, so the new
     * run's lines and its failure are what it shows. */
    void installPageConsoleRetry()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeInstallPage(dir, 47);

        EventStream stream;
        QQmlApplicationEngine engine;
        PageStrings strings;
        engine.rootContext()->setContextObject(&strings);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        window->setProperty("stream", QVariant::fromValue<QObject *>(&stream));
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));

        QObject *console = window->findChild<QObject *>(QStringLiteral("console"));
        QObject *lines = window->findChild<QObject *>(QStringLiteral("lines"));
        QVERIFY(console && lines);
        const auto shown = [window, lines]() {
            QVariant r;
            return QMetaObject::invokeMethod(window, "lastRowShown", Q_RETURN_ARG(QVariant, r), Q_ARG(QVariant, QVariant::fromValue(lines)))
                && r.toBool();
        };
        const auto lastText = [window, lines]() {
            QVariant r;
            QMetaObject::invokeMethod(window, "lastRowText", Q_RETURN_ARG(QVariant, r), Q_ARG(QVariant, QVariant::fromValue(lines)));
            return r.toString();
        };
        const QByteArray plan = fixture("success.jsonl");
        const auto run = [&stream, &plan](const QByteArray &tag) {
            bool ok = stream.feed(plan.left(plan.indexOf('\n') + 1));
            ok = ok && stream.feed(QByteArrayLiteral("{\"t\":\"S\",\"step\":2,\"title\":\"Copy system\"}\n"));
            for (int i = 0; ok && i < 400; i++) {
                ok = stream.feed("{\"t\":\"L\",\"text\":\"" + tag + " line " + QByteArray::number(i) + "\"}\n");
            }
            stream.close(139);
            return ok;
        };

        QVERIFY(run("first run"));
        QTRY_VERIFY(shown());
        QVERIFY(QMetaObject::invokeMethod(lines, "forceActiveFocus"));
        QTest::keyClick(window, Qt::Key_Home);
        QVERIFY(!console->property("follow").toBool());
        QVERIFY(lines->property("atYBeginning").toBool());

        stream.reset();
        QVERIFY(console->property("follow").toBool());
        QVERIFY(run("second run"));
        QTRY_VERIFY(shown());
        QCOMPARE(lastText(), QStringLiteral("failed: The installer's backend stopped unexpectedly (status 139)."));
        QVERIFY(console->property("follow").toBool());
    }

    void keyboards()
    {
        KeyboardModel k;
        k.parse(fixture("evdev.lst"));
        QCOMPARE(k.rowCount(), 3);
        QCOMPARE(k.data(k.index(0), KeyboardModel::DescriptionRole).toString(), QStringLiteral("English (UK)"));
        QCOMPARE(k.description(QStringLiteral("de")), QStringLiteral("German"));
        const QStringList v = k.variants(QStringLiteral("de"));
        QCOMPARE(v.size(), 6);
        QCOMPARE(v.at(0), QString());
        QCOMPARE(v.at(2), QStringLiteral("nodeadkeys"));
        QCOMPARE(k.variants(QStringLiteral("gb")).size(), 2);
        QCOMPARE(k.indexOf(QStringLiteral("pc105")), -1);
        QCOMPARE(k.variantDescription(QStringLiteral("de"), QStringLiteral("nodeadkeys")), QStringLiteral("German (no dead keys)"));
        QCOMPARE(k.variantDescription(QStringLiteral("de"), QString()), QString());
        QCOMPARE(k.variantDescription(QStringLiteral("de"), QStringLiteral("odd")), QStringLiteral("odd"));

        /* A layout with no symbols file is not offered. */
        QByteArray lst = fixture("evdev.lst");
        lst.replace("! layout\n", "! layout\n  custom          A user-defined custom Layout\n");
        KeyboardModel s;
        s.parse(lst, QStringLiteral(FIXTURES_DIR "/xkb/symbols"));
        QCOMPARE(s.rowCount(), 2);
        QCOMPARE(s.indexOf(QStringLiteral("custom")), -1);
        QCOMPARE(s.indexOf(QStringLiteral("gb")), -1);
        QVERIFY(s.indexOf(QStringLiteral("us")) >= 0);
    }

    /* The Keyboard page's choice as the live session types it: kxkbrc
     * lists the layout before us and keeps its other keys. */
    void liveLayout()
    {
        QTemporaryDir home;
        QVERIFY(home.isValid());
        const QString cfg = home.path() + QStringLiteral("/config");
        QVERIFY(QDir().mkpath(cfg));
        write(cfg + QStringLiteral("/kxkbrc"), "[Layout]\nLayoutList=us\nVariantList=\nModel=pc105\n");

        QVERIFY(Backend::writeLiveLayout(cfg, QStringLiteral("de"), QStringLiteral("nodeadkeys")));

        KConfig kxkb(cfg + QStringLiteral("/kxkbrc"), KConfig::SimpleConfig);
        const KConfigGroup layout(&kxkb, QStringLiteral("Layout"));
        QCOMPARE(layout.readEntry("LayoutList", QString()), QStringLiteral("de,us"));
        QCOMPARE(layout.readEntry("VariantList", QString()), QStringLiteral("nodeadkeys,"));
        QCOMPARE(layout.readEntry("Use", false), true);
        QCOMPARE(layout.readEntry("Model", QString()), QStringLiteral("pc105"));

        /* us alone. */
        const QString bare = home.path() + QStringLiteral("/bare");
        QVERIFY(Backend::writeLiveLayout(bare, QStringLiteral("us"), QString()));
        KConfig us(bare + QStringLiteral("/kxkbrc"), KConfig::SimpleConfig);
        QCOMPARE(KConfigGroup(&us, QStringLiteral("Layout")).readEntry("LayoutList", QString()), QStringLiteral("us"));
        QCOMPARE(KConfigGroup(&us, QStringLiteral("Layout")).readEntry("VariantList", QString()), QString());

        /* A name outside XKB's set writes nothing. */
        const QString odd = home.path() + QStringLiteral("/odd");
        QVERIFY(!Backend::writeLiveLayout(odd, QStringLiteral("de\nUse=false"), QString()));
        QVERIFY(!Backend::writeLiveLayout(odd, QStringLiteral("de"), QStringLiteral("a b")));
        QVERIFY(!QFileInfo::exists(odd + QStringLiteral("/kxkbrc")));
    }

    /* The notice reaches a KConfigWatcher on kxkbrc, as KWin's keyboard
     * layout code holds one, naming the [Layout] keys it rewrote. A write
     * without it leaves KWin on the old keymap. */
    void liveLayoutNotice()
    {
        QDBusConnection bus = QDBusConnection::sessionBus();
        QVERIFY2(bus.isConnected(), "the test runs under dbus-run-session");
        KConfigWatcher::Ptr watcher = KConfigWatcher::create(KSharedConfig::openConfig(QStringLiteral("kxkbrc"), KConfig::NoGlobals));
        QSignalSpy spy(watcher.data(), &KConfigWatcher::configChanged);
        QVERIFY(bus.send(Backend::layoutNotice()));
        QVERIFY(spy.wait(5000));
        const KConfigGroup group = spy.first().at(0).value<KConfigGroup>();
        QCOMPARE(group.name(), QStringLiteral("Layout"));
        const QByteArrayList names = spy.first().at(1).value<QByteArrayList>();
        QVERIFY(names.contains("LayoutList"));
        QVERIFY(names.contains("VariantList"));
        QVERIFY(names.contains("Use"));
    }

    void zones()
    {
        const QStringList z = Backend::readZones(QStringLiteral(FIXTURES_DIR "/zone1970.tab"));
        QCOMPARE(z, (QStringList{QStringLiteral("UTC"), QStringLiteral("Africa/Nairobi"), QStringLiteral("America/New_York"),
                                 QStringLiteral("Asia/Kolkata"), QStringLiteral("Europe/Berlin")}));
        QCOMPARE(Backend::readZones(QStringLiteral(FIXTURES_DIR "/absent.tab")), QStringList{QStringLiteral("UTC")});
    }

    /* The release is the record's VERSION; a root with no record gives
     * os-release's VERSION_ID, with "+BUILD_ID" when it has one; a root
     * with neither gives "". */
    void release()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir().mkpath(dir.filePath(QStringLiteral("etc"))));
        auto write = [&](const QString &name, const QByteArray &data) {
            QFile f(dir.filePath(QStringLiteral("etc/") + name));
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            f.write(data);
        };
        QCOMPARE(Backend::readRelease(dir.path()), QString());
        write(QStringLiteral("os-release"), "NAME=\"KDOS\"\nVERSION_ID=0.2.1\n");
        QCOMPARE(Backend::readRelease(dir.path()), QStringLiteral("0.2.1"));
        write(QStringLiteral("os-release"), "NAME=\"KDOS\"\nVERSION_ID=0.2.1\nBUILD_ID=\"047d4b99779b-dirty\"\n");
        QCOMPARE(Backend::readRelease(dir.path()), QStringLiteral("0.2.1+047d4b99779b-dirty"));
        write(QStringLiteral("kdos-release"), "# record\nVERSION=\"0.2.1\"\nBUILD_ID=\"047d4b99779b-dirty\"\n");
        QCOMPARE(Backend::readRelease(dir.path()), QStringLiteral("0.2.1"));
    }

    /* The banner's release is os-release's PRETTY_NAME, the edition
     * included; a root without one gives "KDOS " and the release, and a
     * root naming neither gives "". */
    void releaseName()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir().mkpath(dir.filePath(QStringLiteral("etc"))));
        auto write = [&](const QString &name, const QByteArray &data) {
            QFile f(dir.filePath(QStringLiteral("etc/") + name));
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            f.write(data);
        };
        QCOMPARE(Backend::readReleaseName(dir.path()), QString());
        write(QStringLiteral("os-release"), "NAME=\"KDOS\"\nVERSION_ID=0.3\n");
        QCOMPARE(Backend::readReleaseName(dir.path()), QStringLiteral("KDOS 0.3"));
        write(QStringLiteral("os-release"), "NAME=\"KDOS\"\nPRETTY_NAME=\"KDOS 0.3 — Winter edition\"\nVERSION_ID=\"0.3\"\n");
        QCOMPARE(Backend::readReleaseName(dir.path()), QStringLiteral("KDOS 0.3 — Winter edition"));
    }

    /* Each step state has its boot-log mark and the word a screen reader
     * says for it; a state the stream does not send is waiting. */
    void stepMarkTexts_data()
    {
        QTest::addColumn<QString>("state");
        QTest::addColumn<QString>("mark");
        QTest::addColumn<QString>("words");
        QTest::newRow("done") << QStringLiteral("done") << QStringLiteral("[ OK ]") << QStringLiteral("done");
        QTest::newRow("running") << QStringLiteral("running") << QStringLiteral("[ .. ]") << QStringLiteral("running");
        QTest::newRow("failed") << QStringLiteral("failed") << QStringLiteral("[FAIL]") << QStringLiteral("failed");
        QTest::newRow("skipped") << QStringLiteral("skipped") << QStringLiteral("[SKIP]") << QStringLiteral("skipped");
        QTest::newRow("pending") << QStringLiteral("pending") << QStringLiteral("[    ]") << QStringLiteral("waiting");
        QTest::newRow("unknown") << QStringLiteral("bogus") << QStringLiteral("[    ]") << QStringLiteral("waiting");
        QTest::newRow("empty") << QString() << QStringLiteral("[    ]") << QStringLiteral("waiting");
    }

    void stepMarkTexts()
    {
        QFETCH(QString, state);
        QFETCH(QString, mark);
        QFETCH(QString, words);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString mod = dir.filePath(QStringLiteral("org/kdos/installer"));
        QVERIFY(QDir().mkpath(mod));
        QVERIFY(QFile::copy(QStringLiteral(FIXTURES_DIR "/../../qml/StepMark.qml"), mod + QStringLiteral("/StepMark.qml")));
        write(mod + QStringLiteral("/qmldir"), "module org.kdos.installer\nStepMark 1.0 StepMark.qml\n");
        write(dir.filePath(QStringLiteral("main.qml")),
              "import QtQuick\n"
              "import QtQuick.Window\n"
              "import org.kdos.installer\n"
              "Window {\n"
              "    width: 200; height: 100; visible: true\n"
              "    property alias mark: markItem\n"
              "    StepMark { id: markItem; stepState: \""
                  + state.toUtf8() + "\" }\n"
              "}\n");

        QQmlApplicationEngine engine;
        PageStrings strings;
        engine.rootContext()->setContextObject(&strings);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        QCOMPARE(engine.rootObjects().size(), 1);
        QObject *item = engine.rootObjects().constFirst()->property("mark").value<QObject *>();
        QVERIFY(item);
        QCOMPARE(item->property("text").toString(), mark);
        QCOMPARE(item->property("words").toString(), words);
        QObject *a11y = accessible(item);
        QVERIFY(a11y);
        QCOMPARE(a11y->property("name").toString(), words);
    }

    void live()
    {
        /* An overlay at `/` is the live medium; one under a container's
         * store is not, and an unreadable table is not either. */
        QVERIFY(Backend::liveRoot(QStringLiteral(FIXTURES_DIR "/mounts-live")));
        QVERIFY(!Backend::liveRoot(QStringLiteral(FIXTURES_DIR "/mounts-installed")));
        QVERIFY(!Backend::liveRoot(QStringLiteral(FIXTURES_DIR "/absent.mounts")));
    }

    /* `kdos hardware --json` as Welcome's rows: one for a kind that works,
     * however many devices it has, one for each device that does not, and
     * none for a drive or a keyboard with nothing wrong. A report that could
     * not be read leaves no row and is not the wizard's error. */
    void hardwareIsReadAndDecidesNothing()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const PathFront front(dir);
        const QString kdos = dir.filePath(QStringLiteral("kdos"));
        const auto stand = [&](const QByteArray &body) {
            write(kdos, "#!/bin/sh\n[ \"$*\" = \"hardware --json\" ] || exit 2\n" + body);
            QVERIFY(QFile::setPermissions(kdos, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
        };
        stand("cat <<'E'\n"
              "{\"devices\":["
              "{\"kind\":\"wifi\",\"label\":\"Wi-Fi\",\"name\":\"Marvell 88W8897\",\"level\":\"warn\",\"detail\":\"Its firmware is not installed.\"},"
              "{\"kind\":\"sound\",\"label\":\"Sound\",\"name\":\"One\",\"level\":\"ok\",\"detail\":\"x\"},"
              "{\"kind\":\"sound\",\"label\":\"Sound\",\"name\":\"Two\",\"level\":\"ok\",\"detail\":\"x\"},"
              "{\"kind\":\"camera\",\"label\":\"Camera\",\"name\":\"IPU6\",\"level\":\"skip\",\"detail\":\"Open the camera.\"},"
              "{\"kind\":\"input\",\"label\":\"Keyboard or mouse\",\"name\":\"K\",\"level\":\"ok\",\"detail\":\"x\"},"
              "{\"kind\":\"storage\",\"label\":\"Storage\",\"name\":\"RAID\",\"level\":\"warn\",\"detail\":\"No driver.\"}"
              "],\"advice\":\"Connect a phone.\"}\nE\n");
        Backend b(QStringLiteral("/nonexistent/kinstall"));
        QSignalSpy spy(&b, &Backend::hardwareChanged);
        b.refreshHardware();
        QVERIFY(spy.wait(10000));
        QStringList got;
        for (const QVariant &v : b.hardware()) {
            const QVariantMap r = v.toMap();
            got << r.value(QStringLiteral("key")).toString() + QLatin1Char('=') + r.value(QStringLiteral("value")).toString();
        }
        QCOMPARE(got, (QStringList{QStringLiteral("Wi-Fi=Marvell 88W8897: Its firmware is not installed."), QStringLiteral("Sound=Works"),
                                   QStringLiteral("Camera=IPU6: Open the camera."), QStringLiteral("Storage=RAID: No driver.")}));
        QCOMPARE(b.hardwareAdvice(), QStringLiteral("Connect a phone."));
        stand("echo broken >&2; exit 1\n");
        b.refreshHardware();
        QVERIFY(spy.wait(10000));
        QVERIFY(b.hardware().isEmpty());
        QVERIFY(b.hardwareAdvice().isEmpty());
        QVERIFY(b.error().isEmpty());
    }

    /* Welcome stops when no disk can take the install, saying why in the
     * first refused disk's words, and goes on once one can. Under the
     * probe's memory line it warns and still goes on; at the line, with no
     * MemTotal read or with no line in the probe, it warns of nothing. */
    void welcomeNeedsUsableDisk()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString mod = dir.filePath(QStringLiteral("org/kdos/installer"));
        QVERIFY(QDir().mkpath(mod));
        const QString src = QStringLiteral(FIXTURES_DIR "/../../qml/");
        for (const char *f : {"WizardPage.qml", "TerminalBanner.qml", "Readout.qml", "WelcomePage.qml"}) {
            QVERIFY(QFile::copy(src + QLatin1String(f), mod + QLatin1Char('/') + QLatin1String(f)));
        }
        write(mod + QStringLiteral("/qmldir"),
              "module org.kdos.installer\n"
              "WizardPage 1.0 WizardPage.qml\n"
              "TerminalBanner 1.0 TerminalBanner.qml\n"
              "Readout 1.0 Readout.qml\n"
              "WelcomePage 1.0 WelcomePage.qml\n"
              "singleton Backend 1.0 Backend.qml\n");
        write(mod + QStringLiteral("/Backend.qml"),
              "pragma Singleton\n"
              "import QtQuick\n"
              "QtObject {\n"
              "    property var probe: ({ disks: [{ path: \"/dev/sda\", fits: false, problem: \"/dev/sda is the medium this runs from\" }] })\n"
              "    property bool busy: false\n"
              "    property var hardware: []\n"
              "    property string hardwareAdvice: \"\"\n"
              "    property string release: \"0.3\"\n"
              "    property string releaseName: \"KDOS 0.3 — Winter edition\"\n"
              "    property var timeZones: [\"UTC\", \"Europe/Berlin\", \"Europe/Paris\"]\n"
              "    property QtObject answers: QtObject {\n"
              "        signal changed()\n"
              "        property string timezone: \"UTC\"\n"
              "    }\n"
              "    function localTime(z) { return \"12:00\"; }\n"
              "    function formatSize(b) { return b + \" B\"; }\n"
              "    function installSizeText(p) { return \"—\"; }\n"
              "}\n");
        write(dir.filePath(QStringLiteral("main.qml")),
              "import QtQuick\n"
              "import QtQuick.Window\n"
              "import org.kde.kirigami as Kirigami\n"
              "import org.kdos.installer\n"
              "Window {\n"
              "    width: 900; height: 700; visible: true\n"
              "    readonly property real gridUnit: Kirigami.Units.gridUnit\n"
              "    property alias page: pageItem\n"
              "    function setProbe(p) { Backend.probe = p; }\n"
              "    function setHardware(rows, advice) { Backend.hardware = rows; Backend.hardwareAdvice = advice; }\n"
              "    WelcomePage { id: pageItem; anchors.fill: parent }\n"
              "}\n");

        QQmlApplicationEngine engine;
        PageStrings strings;
        engine.rootContext()->setContextObject(&strings);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        QCOMPARE(engine.rootObjects().size(), 1);
        QObject *page = engine.rootObjects().constFirst()->property("page").value<QObject *>();
        QVERIFY(page);
        QCOMPARE(page->property("complete").toBool(), false);
        QCOMPARE(page->property("problem").toString(), QStringLiteral("No disk here can take the install: /dev/sda is the medium this runs from."));

        QVERIFY(QMetaObject::invokeMethod(engine.rootObjects().constFirst(), "setProbe",
                                          Q_ARG(QVariant, QVariant(QVariantMap{{QStringLiteral("disks"),
                                          QVariantList{QVariantMap{{QStringLiteral("path"), QStringLiteral("/dev/sda")},
                                                                   {QStringLiteral("fits"), false},
                                                                   {QStringLiteral("problem"), QStringLiteral("/dev/sda is the medium this runs from")}},
                                                       QVariantMap{{QStringLiteral("path"), QStringLiteral("/dev/vda")}, {QStringLiteral("fits"), true}}}}}))));
        QCOMPARE(page->property("complete").toBool(), true);
        QCOMPARE(page->property("problem").toString(), QString());
        QObject *memory = page->findChild<QObject *>(QStringLiteral("memoryLow"));
        QVERIFY(memory);
        QCOMPARE(memory->property("visible").toBool(), false);

        const QVariantList usable{QVariantMap{{QStringLiteral("path"), QStringLiteral("/dev/vda")}, {QStringLiteral("fits"), true}}};
        const auto withMemory = [&](const QVariant &kb, const QVariant &line) {
            QVariantMap p{{QStringLiteral("disks"), usable}};
            if (kb.isValid()) {
                p.insert(QStringLiteral("memory_kb"), kb);
            }
            if (line.isValid()) {
                p.insert(QStringLiteral("memory_low_kb"), line);
            }
            QVERIFY(QMetaObject::invokeMethod(engine.rootObjects().constFirst(), "setProbe", Q_ARG(QVariant, QVariant(p))));
        };
        withMemory(1989632, 2883584);
        QCOMPARE(page->property("memoryLow").toBool(), true);
        QCOMPARE(memory->property("visible").toBool(), true);
        QVERIFY(memory->property("text").toString().contains(QStringLiteral("2037383168 B of memory, less than the 4 GB KDOS needs")));
        QCOMPARE(page->property("complete").toBool(), true);
        QCOMPARE(page->property("problem").toString(), QString());
        withMemory(2883584, 2883584);
        QCOMPARE(page->property("memoryLow").toBool(), false);
        withMemory(0, 2883584);
        QCOMPARE(page->property("memoryLow").toBool(), false);
        withMemory(1989632, QVariant());
        QCOMPARE(page->property("memoryLow").toBool(), false);
        QCOMPARE(memory->property("visible").toBool(), false);

        /* What works here is said and stops nothing. */
        QObject *hardware = page->findChild<QObject *>(QStringLiteral("hardware"));
        QObject *advice = page->findChild<QObject *>(QStringLiteral("hardwareAdvice"));
        QVERIFY(hardware && advice);
        QCOMPARE(hardware->property("visible").toBool(), false);
        QCOMPARE(advice->property("visible").toBool(), false);
        const QVariantList rows{QVariantMap{{QStringLiteral("key"), QStringLiteral("Wi-Fi")}, {QStringLiteral("value"), QStringLiteral("no firmware")}}};
        QVERIFY(QMetaObject::invokeMethod(engine.rootObjects().constFirst(), "setHardware", Q_ARG(QVariant, QVariant(rows)),
                                          Q_ARG(QVariant, QVariant(QStringLiteral("Connect a phone.")))));
        QCOMPARE(hardware->property("visible").toBool(), true);
        QCOMPARE(advice->property("visible").toBool(), true);
        QCOMPARE(advice->property("text").toString(), QStringLiteral("Connect a phone."));
        QCOMPARE(page->property("complete").toBool(), true);

        /* The machine is a readout beside the banner, which carries the
         * release's name; a window held under the installer's own minimum
         * width (40 grid units, Main.qml), which only a narrower screen
         * does, keeps the readout and drops the banner. */
        QObject *banner = page->findChild<QObject *>(QStringLiteral("banner"));
        QVERIFY(banner);
        QObject *machine = page->findChild<QObject *>(QStringLiteral("machine"));
        QVERIFY(machine);
        QVERIFY(banner->property("visible").toBool());
        QCOMPARE(banner->property("release").toString(), QStringLiteral("KDOS 0.3 — Winter edition"));
        QVERIFY(machine->property("visible").toBool());
        auto *window = qobject_cast<QWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        const int least = qRound(window->property("gridUnit").toReal() * 40);
        QCOMPARE(banner->property("minimumWindowWidth").toInt(), least);
        window->setWidth(least - 1);
        QTRY_VERIFY(!banner->property("visible").toBool());
        QVERIFY(machine->property("visible").toBool());
        window->setWidth(least);
        QTRY_VERIFY(banner->property("visible").toBool());

        /* A filter that leaves the chosen zone out keeps it chosen: the
         * combo shows the zone alone, whole, and the line under it says
         * what the filter did; with the zone among the matches the line
         * is gone. */
        QObject *filter = page->findChild<QObject *>(QStringLiteral("zoneFilter"));
        QObject *zone = page->findChild<QObject *>(QStringLiteral("zone"));
        QObject *hint = page->findChild<QObject *>(QStringLiteral("zoneHint"));
        QVERIFY(filter && zone && hint);
        QCOMPARE(zone->property("displayText").toString(), QStringLiteral("UTC"));
        QCOMPARE(hint->property("visible").toBool(), false);
        /* A screen reader hears the chosen zone with the combo's name. */
        QVERIFY(accessible(zone));
        QCOMPARE(accessible(zone)->property("name").toString(), QStringLiteral("Time zone: UTC"));
        filter->setProperty("text", QStringLiteral("zzz"));
        QCOMPARE(zone->property("displayText").toString(), QStringLiteral("UTC"));
        QCOMPARE(hint->property("visible").toBool(), true);
        QCOMPARE(hint->property("text").toString(), QStringLiteral("No zone matches the filter; UTC stays chosen."));
        filter->setProperty("text", QStringLiteral("europe"));
        QCOMPARE(zone->property("displayText").toString(), QStringLiteral("UTC"));
        QCOMPARE(zone->property("currentIndex").toInt(), -1);
        QCOMPARE(hint->property("visible").toBool(), true);
        QCOMPARE(hint->property("text").toString(), QStringLiteral("UTC is not among the matches; choose one to change it."));
        filter->setProperty("text", QString());
        QCOMPARE(zone->property("displayText").toString(), QStringLiteral("UTC"));
        QCOMPARE(zone->property("currentIndex").toInt(), 0);
        QCOMPARE(hint->property("visible").toBool(), false);
    }

    /* A disk and what an erase destroys, in the words the Disk page's row,
     * the Summary's banner and the prompt share: a two-slot install's disk
     * names its ESP by label and its physical volume partition by group,
     * never as blkid's LVM2_member; a whole-disk PV names its group, a
     * written stick its ISO 9660 image, and an empty disk lists nothing to
     * destroy. */
    void diskWords()
    {
        const auto part = [](const char *fstype, const char *label, double sectors, bool esp, bool biosBoot, const char *vg) {
            return QVariantMap{{QStringLiteral("fstype"), QString::fromUtf8(fstype)},
                               {QStringLiteral("label"), QString::fromUtf8(label)},
                               {QStringLiteral("sectors"), sectors},
                               {QStringLiteral("esp"), esp},
                               {QStringLiteral("bios_boot"), biosBoot},
                               {QStringLiteral("vg"), QString::fromUtf8(vg)}};
        };
        const auto size = [](double sectors) {
            return KFormat().formatByteSize(sectors * 512, 1);
        };
        const QVariantMap reinstall{
            {QStringLiteral("path"), QStringLiteral("/dev/vda")},
            {QStringLiteral("model"), QString()},
            {QStringLiteral("bytes"), 30.0 * 1073741824},
            {QStringLiteral("fstype"), QString()},
            {QStringLiteral("partitions"),
             QVariantList{part("vfat", "KDOS_EFI", 1048576, true, false, ""), part("", "", 2048, false, true, ""),
                          part("LVM2_member", "", 61861854, false, false, "kdos")}}};
        const QString contents = QStringLiteral("EFI system “KDOS_EFI” %1, BIOS boot %2, LVM physical volume (volume group kdos) %3")
                                     .arg(size(1048576), size(2048), size(61861854));
        QCOMPARE(Backend::diskContents(reinstall), contents);
        QCOMPARE(Backend::diskHolds(reinstall), QStringLiteral("Holds: ") + contents);
        QVERIFY(!Backend::diskHolds(reinstall).contains(QStringLiteral("LVM2_member")));
        QCOMPARE(Backend::diskTitle(reinstall), QStringLiteral("Disk, %1 (/dev/vda)").arg(KFormat().formatByteSize(30.0 * 1073741824, 1)));

        const QVariantMap windows{{QStringLiteral("path"), QStringLiteral("/dev/nvme0n1")},
                                  {QStringLiteral("model"), QStringLiteral("QEMU NVMe Ctrl")},
                                  {QStringLiteral("sectors"), 62914560.0},
                                  {QStringLiteral("partitions"),
                                   QVariantList{part("ntfs", "Windows", 37748736, false, false, ""),
                                                part("ext4", "linuxhome", 23068672, false, false, "")}}};
        QCOMPARE(Backend::diskContents(windows),
                 QStringLiteral("ntfs “Windows” %1, ext4 “linuxhome” %2").arg(size(37748736), size(23068672)));
        QCOMPARE(Backend::diskTitle(windows), QStringLiteral("QEMU NVMe Ctrl, %1 (/dev/nvme0n1)").arg(size(62914560)));

        const QVariantMap pv{{QStringLiteral("path"), QStringLiteral("/dev/sdb")},
                             {QStringLiteral("fstype"), QStringLiteral("LVM2_member")},
                             {QStringLiteral("vg"), QStringLiteral("kdos")},
                             {QStringLiteral("partitions"), QVariantList{}}};
        QCOMPARE(Backend::diskContents(pv), QStringLiteral("LVM physical volume (volume group kdos)"));
        QCOMPARE(Backend::diskHolds(pv), QStringLiteral("LVM physical volume (volume group kdos)"));

        /* A written stick: the image on the whole device, never its
         * hybrid partitions as empty. */
        const double image = 3463680.0 * 512;
        const QVariantMap stick{{QStringLiteral("path"), QStringLiteral("/dev/sda")},
                                {QStringLiteral("fstype"), QStringLiteral("iso9660")},
                                {QStringLiteral("label"), QStringLiteral("KDOS_LIVE")},
                                {QStringLiteral("fs_bytes"), image},
                                {QStringLiteral("iso_image"), true},
                                {QStringLiteral("partitions"),
                                 QVariantList{part("", "", 64, false, false, ""), part("vfat", "", 4096, true, false, ""),
                                              part("", "", 3463680, false, false, "")}}};
        QCOMPARE(Backend::diskHolds(stick),
                 QStringLiteral("Holds: ISO 9660 image “KDOS_LIVE” on the whole disk, %1").arg(KFormat().formatByteSize(image, 1)));
        QVERIFY(!Backend::diskHolds(stick).contains(QStringLiteral("empty")));
        QVariantMap unlabelled = stick;
        unlabelled.insert(QStringLiteral("label"), QString());
        unlabelled.insert(QStringLiteral("fs_bytes"), 0.0);
        unlabelled.insert(QStringLiteral("partitions"), QVariantList{});
        QCOMPARE(Backend::diskContents(unlabelled), QStringLiteral("ISO 9660 image on the whole disk"));
        /* Repartitioned over the image: the descriptor still names the
         * whole device, but the partitions are what an erase destroys. */
        QVariantMap repartitioned = stick;
        repartitioned.insert(QStringLiteral("iso_image"), false);
        repartitioned.insert(QStringLiteral("partitions"), QVariantList{part("ext4", "data", 62912512, false, false, "")});
        QCOMPARE(Backend::diskHolds(repartitioned), QStringLiteral("Holds: ext4 “data” %1").arg(size(62912512)));

        /* A Ventoy stick: the boot partition's node is remapped to the
         * ISO, so the partition is named as Ventoy's, never by what the
         * node reads; another mapping by its dm name. */
        QVariantMap vtoyefi = part("vfat", "VTOYEFI", 65536, true, false, "");
        vtoyefi.insert(QStringLiteral("remap"), QStringLiteral("ventoy"));
        const QVariantMap ventoy{{QStringLiteral("path"), QStringLiteral("/dev/sda")},
                                 {QStringLiteral("partitions"), QVariantList{part("exfat", "Ventoy", 16777216, false, false, ""), vtoyefi}}};
        QCOMPARE(Backend::diskHolds(ventoy),
                 QStringLiteral("Holds: exfat “Ventoy” %1, Ventoy's boot partition %2").arg(size(16777216), size(65536)));
        vtoyefi.insert(QStringLiteral("remap"), QStringLiteral("isodata"));
        QCOMPARE(Backend::partitionText(vtoyefi), QStringLiteral("mapped to isodata %1").arg(size(65536)));

        const QVariantMap empty{{QStringLiteral("path"), QStringLiteral("/dev/sdc")}, {QStringLiteral("partitions"), QVariantList{}}};
        QCOMPARE(Backend::diskContents(empty), QString());
        QCOMPARE(Backend::diskHolds(empty), QStringLiteral("Empty"));

        /* The reuse plan names each partition it formats by node and
         * contents; a logical volume, in no partition list, by its path. */
        QVariantMap esp = part("vfat", "KDOS_EFI", 1048576, true, false, "");
        esp.insert(QStringLiteral("path"), QStringLiteral("/dev/vda1"));
        QVariantMap fat = part("vfat", "PHOTOS", 1048576, false, false, "");
        fat.insert(QStringLiteral("path"), QStringLiteral("/dev/sdb1"));
        const QVariantMap probe{{QStringLiteral("disks"),
                                 QVariantList{QVariantMap{{QStringLiteral("path"), QStringLiteral("/dev/vda")},
                                                          {QStringLiteral("partitions"), QVariantList{esp}}}}}};
        QCOMPARE(Backend::partitionNamed(probe, QStringLiteral("/dev/vda1")),
                 QStringLiteral("/dev/vda1 (EFI system “KDOS_EFI” %1)").arg(size(1048576)));
        QCOMPARE(Backend::partitionNamed(probe, QStringLiteral("/dev/mapper/kdos-root_a")), QStringLiteral("/dev/mapper/kdos-root_a"));

        /* Only a lone partition typed as an ESP is chosen unasked: a lone
         * FAT data partition would be formatted by default. */
        QCOMPARE(Backend::soleEsp(QVariantList{esp}), QStringLiteral("/dev/vda1"));
        QCOMPARE(Backend::soleEsp(QVariantList{fat}), QString());
        QCOMPARE(Backend::soleEsp(QVariantList{esp, fat}), QString());
        QCOMPARE(Backend::soleEsp(QVariantList{}), QString());
    }

    /* The install size is what the copy writes, the total the copy line
     * counts to, split when there is a box store of 1 MiB or more (below
     * that it is the store's empty directories); a probe handed root's
     * payload takes root's figures. */
    void installSize()
    {
        const auto size = [](double b) { return KFormat().formatByteSize(b, 1); };
        const double sys = 4.4 * 1073741824, store = 0.7 * 1073741824;
        QCOMPARE(Backend::installSize({{QStringLiteral("copy_system_bytes"), sys}, {QStringLiteral("copy_store_bytes"), 0.0}}), size(sys));
        QCOMPARE(Backend::installSize({{QStringLiteral("copy_system_bytes"), sys}, {QStringLiteral("copy_store_bytes"), store}}),
                 QStringLiteral("%1 — %2 system and %3 boxed-app store").arg(size(sys + store), size(sys), size(store)));
        const double empty = 120 * 1024.0, big = 1.9 * 1073741824;
        QCOMPARE(Backend::installSize({{QStringLiteral("copy_system_bytes"), sys}, {QStringLiteral("copy_store_bytes"), empty}}), size(sys + empty));
        QCOMPARE(Backend::installSize({{QStringLiteral("copy_system_bytes"), sys}, {QStringLiteral("copy_store_bytes"), big}}),
                 QStringLiteral("%1 — %2 system and %3 boxed-app store").arg(size(sys + big), size(sys), size(big)));
        QCOMPARE(Backend::installSize({{QStringLiteral("payload_kb"), 5345280.0}}), QStringLiteral("—"));

        const QVariantMap root{{QStringLiteral("copy_system_bytes"), sys}, {QStringLiteral("copy_store_bytes"), store}};
        const QVariantMap given{{QStringLiteral("payload_kb"), 5345280.0},
                                {QStringLiteral("copy_system_bytes"), QVariant()},
                                {QStringLiteral("copy_store_bytes"), QVariant()}};
        QCOMPARE(Backend::withCopyBytes(given, root).value(QStringLiteral("copy_system_bytes")).toDouble(), sys);
        QCOMPARE(Backend::withCopyBytes(given, root).value(QStringLiteral("copy_store_bytes")).toDouble(), store);
        const QVariantMap walked{{QStringLiteral("copy_system_bytes"), 1024.0}, {QStringLiteral("copy_store_bytes"), 0.0}};
        QCOMPARE(Backend::withCopyBytes(walked, root), walked);
    }

    /* The Summary's swap row names the kind the plan makes. */
    void swapText()
    {
        const QVariantMap file{{QStringLiteral("swap"), QStringLiteral("file")}, {QStringLiteral("swap_mb"), 4096}, {QStringLiteral("lvm"), QVariant()}};
        QCOMPARE(Backend::swapText(file), QStringLiteral("4096 MiB, a file in the root"));
        QVariantMap part = file;
        part.insert(QStringLiteral("swap"), QStringLiteral("partition"));
        QCOMPARE(Backend::swapText(part), QStringLiteral("4096 MiB, a partition"));
        /* One slot on LVM: the swap is a file in the root. */
        QVariantMap oneSlot = file;
        oneSlot.insert(QStringLiteral("lvm"), QVariantMap{{QStringLiteral("ab"), false}, {QStringLiteral("swap_mb"), 0}});
        QCOMPARE(Backend::swapText(oneSlot), QStringLiteral("4096 MiB, a file in the root"));
        /* Two slots make it a volume, whichever kind was asked for. */
        QVariantMap ab = part;
        ab.insert(QStringLiteral("lvm"), QVariantMap{{QStringLiteral("ab"), true}, {QStringLiteral("swap_mb"), 4096}});
        QCOMPARE(Backend::swapText(ab), QStringLiteral("4096 MiB, a volume in the group"));
        const QVariantMap none{{QStringLiteral("swap"), QStringLiteral("none")}, {QStringLiteral("swap_mb"), 0}};
        QCOMPARE(Backend::swapText(none), QStringLiteral("None"));
    }

    void diskPlan()
    {
        /* A disk with no partitions leaves the reuse plan nothing to use,
         * so choosing one turns to the erase plan; any other keeps it. */
        QCOMPARE(Backend::diskPlan(QStringLiteral("reuse"), 0), QStringLiteral("wipe"));
        QCOMPARE(Backend::diskPlan(QStringLiteral("wipe"), 0), QStringLiteral("wipe"));
        QCOMPARE(Backend::diskPlan(QStringLiteral("reuse"), 2), QStringLiteral("reuse"));
        QCOMPARE(Backend::diskPlan(QStringLiteral("wipe"), 2), QStringLiteral("wipe"));
    }

    void dumpArgs()
    {
        /* Root's payload goes to every plan, root's or not, and to a probe
         * as this user, so the Disk page's plan decides on the Summary's
         * number; a root probe takes none and measures again, the dumps
         * that size nothing take none, and before a root probe there is
         * none. */
        const QVariantMap root{{QStringLiteral("payload_kb"), 4963328.0}, {QStringLiteral("appbox_kb"), 2048.0}};
        const QStringList payload{QStringLiteral("--payload-kb"), QStringLiteral("4963328"), QStringLiteral("--appbox-kb"),
                                  QStringLiteral("2048")};
        const QStringList answers{QStringLiteral("--config"), QStringLiteral("-")};
        const QStringList plan{QStringLiteral("--dump"), QStringLiteral("plan"), QStringLiteral("--json")};
        const QStringList probe{QStringLiteral("--dump"), QStringLiteral("probe"), QStringLiteral("--json")};
        QCOMPARE(Backend::dumpArgs(QStringLiteral("plan"), true, root), answers + payload + plan);
        QCOMPARE(Backend::dumpArgs(QStringLiteral("probe"), true, root), answers + payload + probe);
        QCOMPARE(Backend::dumpArgs(QStringLiteral("plan"), true, root, true), answers + payload + plan);
        QCOMPARE(Backend::dumpArgs(QStringLiteral("probe"), true, root, true), answers + probe);
        QCOMPARE(Backend::dumpArgs(QStringLiteral("plan"), true, {}), answers + plan);
        QCOMPARE(Backend::dumpArgs(QStringLiteral("look"), false, root),
                 (QStringList{QStringLiteral("--dump"), QStringLiteral("look"), QStringLiteral("--json")}));
        /* The resolve dump's free space after the install is the plan's. */
        QCOMPARE(Backend::dumpArgs(QStringLiteral("resolve"), true, root),
                 (answers + payload + QStringList{QStringLiteral("--dump"), QStringLiteral("resolve"), QStringLiteral("--json")}));
        QCOMPARE(Backend::dumpArgs(QStringLiteral("apps"), true, root),
                 (answers + QStringList{QStringLiteral("--dump"), QStringLiteral("apps"), QStringLiteral("--json")}));
    }

    /* Every QML file in qml/ is in the module's QML_FILES: a component the
     * module does not carry is an unknown type at run time, and the page
     * that uses it fails to load. */
    void moduleListsEveryFile()
    {
        QFile cmake(QStringLiteral(FIXTURES_DIR "/../../CMakeLists.txt"));
        QVERIFY(cmake.open(QIODevice::ReadOnly));
        const QString text = QString::fromUtf8(cmake.readAll());
        const QStringList files = QDir(QStringLiteral(FIXTURES_DIR "/../../qml")).entryList({QStringLiteral("*.qml")}, QDir::Files);
        QVERIFY(files.contains(QStringLiteral("Main.qml")));
        for (const QString &f : files) {
            QVERIFY2(text.contains(QStringLiteral("qml/") + f), qPrintable(QStringLiteral("qml/%1 is not in qt_add_qml_module's QML_FILES").arg(f)));
        }
    }

    /* The Encryption and Account pages from the source tree, `page` of
     * them beside an 11-grid-unit step list in a window `units` grid units
     * wide, under a Backend holding the answers both read. */
    static void writePasswordPage(const QTemporaryDir &dir, const QString &page, int units)
    {
        const QString mod = dir.filePath(QStringLiteral("org/kdos/installer"));
        if (!QDir().mkpath(mod)) {
            qFatal("cannot make %s", qPrintable(mod));
        }
        const QString src = QStringLiteral(FIXTURES_DIR "/../../qml/");
        for (const char *f : {"WizardPage.qml", "StrengthLabel.qml", "EncryptionPage.qml", "AccountPage.qml"}) {
            if (!QFile::copy(src + QLatin1String(f), mod + QLatin1Char('/') + QLatin1String(f))) {
                qFatal("cannot copy %s", f);
            }
        }
        write(mod + QStringLiteral("/qmldir"),
              "module org.kdos.installer\n"
              "WizardPage 1.0 WizardPage.qml\n"
              "StrengthLabel 1.0 StrengthLabel.qml\n"
              "EncryptionPage 1.0 EncryptionPage.qml\n"
              "AccountPage 1.0 AccountPage.qml\n"
              "singleton Backend 1.0 Backend.qml\n");
        write(mod + QStringLiteral("/Backend.qml"),
              "pragma Singleton\n"
              "import QtQuick\n"
              "QtObject {\n"
              "    property var plan: ({ab: false})\n"
              "    property var consoleKeymap: ({keymap: \"de-latin1-nodeadkeys\", latin: true, judged: true})\n"
              "    function refreshConsoleKeymap() {}\n"
              "    function consoleMisses(s) { return s.indexOf(\"^\") >= 0 ? \"^\" : \"\"; }\n"
              "    property QtObject answers: QtObject {\n"
              "        property bool luks: true\n"
              "        property bool luksConsoleAck: false\n"
              "        property string plan: \"wipe\"\n"
              "        property string swap: \"file\"\n"
              "        property bool autologin: false\n"
              "        property bool autologinLock: false\n"
              "        property bool oem: false\n"
              "        property bool admin: true\n"
              "        property bool rootLocked: false\n"
              "        property string hostname: \"kdos\"\n"
              "        property string username: \"ann\"\n"
              "        property string fullname\n"
              "        property string password\n"
              "        property string rootPassword\n"
              "        property string luksPassphrase\n"
              "        function fitsAnswerFile(s) { return true; }\n"
              "        function hostnameOk(s) { return true; }\n"
              "        function fullnameOk(s) { return true; }\n"
              "        function fullnameFits(s) { return true; }\n"
              "        function secretFits(s) { return unescape(encodeURIComponent(s)).length <= 127; }\n"
              "        function usernameOk(s) { return true; }\n"
              "        function usernameReserved(s) { return false; }\n"
              "        function suggestUsername(s) { return \"ann\"; }\n"
              "    }\n"
              "}\n");
        write(dir.filePath(QStringLiteral("main.qml")),
              "import QtQuick\n"
              "import QtQuick.Window\n"
              "import org.kde.kirigami as Kirigami\n"
              "import org.kdos.installer\n"
              "Window {\n"
              "    width: Kirigami.Units.gridUnit * "
                  + QByteArray::number(units)
                  + "\n"
                    "    height: 752\n"
                    "    visible: true\n"
                    "    function rightEdge(item) { return item.mapToItem(pageItem, item.width, 0).x; }\n"
                    "    function topOf(item) { return item.mapToItem(null, 0, 0).y; }\n"
                    "    property real pageWidth: pageItem.width\n"
                    "    property string problem: pageItem.problem\n"
                    "    property bool complete: pageItem.complete\n"
                    "    function setSwap(s) { Backend.answers.swap = s; }\n"
                    "    function setAck(on) { Backend.answers.luksConsoleAck = on; }\n"
                    "    "
                  + page.toUtf8()
                  + " { id: pageItem; x: Kirigami.Units.gridUnit * 11; width: parent.width - x; height: parent.height }\n"
                    "}\n");
    }

    void revealByKeyboard_data()
    {
        QTest::addColumn<QString>("page");
        QTest::addColumn<int>("pair");
        QTest::addColumn<int>("units");
        QTest::newRow("encryption") << QStringLiteral("EncryptionPage") << 0 << 58;
        QTest::newRow("account") << QStringLiteral("AccountPage") << 0 << 58;
        QTest::newRow("root") << QStringLiteral("AccountPage") << 1 << 58;
        QTest::newRow("encryption, narrowest window") << QStringLiteral("EncryptionPage") << 0 << 40;
        QTest::newRow("account, narrowest window") << QStringLiteral("AccountPage") << 0 << 40;
    }

    /* Type, Tab, type, Shift+Tab, Space: while only the first field holds
     * text the page asks for the second, and neither the first's strength
     * line nor the second field moves; what is typed after the Tab lands
     * in the second field, Shift+Tab from it stops on the first field's
     * reveal button, and Space there shows the first field's text and types
     * nothing into it. The page sits beside an 11-grid-unit step list, as
     * in the installer's window. At the default width of 58 grid units the
     * short advice under the first field sits on one line; at the minimum
     * of 40 the form and its advice stay inside the page. */
    void revealByKeyboard()
    {
        QFETCH(QString, page);
        QFETCH(int, pair);
        QFETCH(int, units);

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writePasswordPage(dir, page, units);

        QQmlApplicationEngine engine;
        PageStrings strings;
        engine.rootContext()->setContextObject(&strings);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));

        /* The password fields in the order the page declares them. */
        QList<QObject *> fields;
        const auto all = window->findChildren<QObject *>();
        for (QObject *o : all) {
            if (o->metaObject()->indexOfProperty("showPassword") >= 0 && o->metaObject()->indexOfProperty("echoMode") >= 0) {
                fields << o;
            }
        }
        QVERIFY(fields.size() >= 2 * pair + 2);
        QObject *first = fields.at(2 * pair);
        QObject *second = fields.at(2 * pair + 1);
        /* On the account's pair, the name and root's pair are answered, so
         * the reason shown is the pair's own. */
        if (page == QStringLiteral("AccountPage") && pair == 0) {
            QObject *name = window->findChild<QObject *>(QStringLiteral("fullname"));
            QVERIFY(name && fields.size() >= 4);
            name->setProperty("text", QStringLiteral("Ann"));
            fields.at(2)->setProperty("text", QStringLiteral("rootroot"));
            fields.at(3)->setProperty("text", QStringLiteral("rootroot"));
        }

        /* The first field's strength line, and where the second field sits
         * with nothing typed. */
        QObject *hint = nullptr;
        for (QObject *o : all) {
            if (o->metaObject()->indexOfProperty("shortAdvice") >= 0 && o->property("field").value<QObject *>() == first) {
                hint = o;
            }
        }
        QVERIFY(hint);
        QVERIFY(hint->property("visible").toBool());
        const auto topOf = [window](QObject *o) {
            QVariant y;
            if (!QMetaObject::invokeMethod(window, "topOf", Q_RETURN_ARG(QVariant, y), Q_ARG(QVariant, QVariant::fromValue(o)))) {
                qFatal("topOf failed");
            }
            return y.toReal();
        };
        QTest::qWait(100);
        const qreal emptyHeight = hint->property("height").toReal();
        const qreal emptyTop = topOf(second);
        QVERIFY(emptyHeight > 0);

        QVERIFY(QMetaObject::invokeMethod(first, "forceActiveFocus"));
        for (char c : {'a', 'b', 'c', 'd'}) {
            QTest::keyClick(window, c);
        }
        /* The first field typed in, the second empty: the page asks for the
         * second, never a mismatch, and nothing below the first moved. */
        QCOMPARE(window->property("problem").toString(),
                 page == QStringLiteral("EncryptionPage") ? QStringLiteral("Type the passphrase again.")
                 : pair == 1                              ? QStringLiteral("Type root's password again.")
                                                          : QStringLiteral("Type the password again."));
        QTest::qWait(100);
        QCOMPARE(hint->property("height").toReal(), emptyHeight);
        QCOMPARE(topOf(second), emptyTop);
        QTest::keyClick(window, Qt::Key_Tab);
        for (char c : {'a', 'b', 'c', 'd'}) {
            QTest::keyClick(window, c);
        }
        QCOMPARE(first->property("text").toString(), QStringLiteral("abcd"));
        QCOMPARE(second->property("text").toString(), QStringLiteral("abcd"));

        QCOMPARE(hint->property("secret").toString(), QStringLiteral("abcd"));
        QCOMPARE(hint->property("text").toString(), hint->property("shortAdvice").toString());
        if (units == 58) {
            QTRY_COMPARE(hint->property("lineCount").toInt(), 1);
        } else {
            const qreal pageWidth = window->property("pageWidth").toReal();
            QVERIFY(pageWidth > 0);
            for (QObject *o : {hint, second}) {
                QVariant right;
                QVERIFY(QMetaObject::invokeMethod(window, "rightEdge", Q_RETURN_ARG(QVariant, right), Q_ARG(QVariant, QVariant::fromValue(o))));
                QVERIFY2(right.toReal() <= pageWidth + 0.5,
                         qPrintable(QStringLiteral("%1 ends at %2 on a page %3 wide")
                                        .arg(QLatin1String(o->metaObject()->className()))
                                        .arg(right.toReal())
                                        .arg(pageWidth)));
            }
        }

        QTest::keyClick(window, Qt::Key_Backtab, Qt::ShiftModifier);
        QObject *focus = window->property("activeFocusItem").value<QObject *>();
        QVERIFY(focus);
        QVERIFY2(focus != first, "Shift+Tab from the second field stopped in the first field, not on its reveal button");
        bool inside = false;
        for (QObject *up = focus; up && !inside; up = up->property("parent").value<QObject *>()) {
            inside = up == first;
        }
        QVERIFY2(inside, qPrintable(QStringLiteral("Shift+Tab from the second field went to %1").arg(QLatin1String(focus->metaObject()->className()))));

        QVERIFY(!first->property("showPassword").toBool());
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(first->property("showPassword").toBool());
        QCOMPARE(first->property("text").toString(), QStringLiteral("abcd"));

        /* Over kinstall's 127 bytes the pair is refused with the limit,
         * here 64 two-byte letters, never cut; at the limit it passes this
         * rule. */
        const QString longest = QString(63, QChar(0xe9)) + QLatin1Char('a');
        const QString over = QString(64, QChar(0xe9));
        for (const QString &s : {over, longest}) {
            first->setProperty("text", s);
            second->setProperty("text", s);
            const QString why = window->property("problem").toString();
            QCOMPARE(why.contains(QStringLiteral("at most 127 bytes")), s == over);
        }
        /* A swap partition beside one encrypted root is refused on the
         * Encryption page, before the Summary. */
        if (page == QStringLiteral("EncryptionPage")) {
            QVERIFY(QMetaObject::invokeMethod(window, "setSwap", Q_ARG(QVariant, QStringLiteral("partition"))));
            QVERIFY(window->property("problem").toString().contains(QStringLiteral("cannot have a swap partition")));
            QVERIFY(QMetaObject::invokeMethod(window, "setSwap", Q_ARG(QVariant, QStringLiteral("file"))));

            /* A character the boot prompt's keymap types on another key
             * holds the page until the person says the passphrase can be
             * typed there; a new passphrase takes that word back. */
            first->setProperty("text", QStringLiteral("a^b"));
            second->setProperty("text", QStringLiteral("a^b"));
            QVERIFY(!window->property("complete").toBool());
            QVERIFY(window->property("problem").toString().contains(QStringLiteral("confirm that you can type it at the boot prompt")));
            QVERIFY(QMetaObject::invokeMethod(window, "setAck", Q_ARG(QVariant, true)));
            QVERIFY(window->property("complete").toBool());
            first->setProperty("text", QStringLiteral("a^bc"));
            second->setProperty("text", QStringLiteral("a^bc"));
            QVERIFY(!window->property("complete").toBool());
            first->setProperty("text", QStringLiteral("abc"));
            second->setProperty("text", QStringLiteral("abc"));
            QVERIFY(window->property("complete").toBool());
        }
    }

    /* The Account page's two choices are one radio group under one Tab
     * stop: Tab reaches the chosen radio and goes on past the other, the
     * arrow keys move to the other and choose it, and Shift+Tab comes back
     * to the chosen one. */
    void accountKindOneTabStop()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writePasswordPage(dir, QStringLiteral("AccountPage"), 58);

        QQmlApplicationEngine engine;
        PageStrings strings;
        engine.rootContext()->setContextObject(&strings);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));
        QObject *backend = engine.singletonInstance<QObject *>("org.kdos.installer", "Backend");
        QVERIFY(backend);
        QObject *answers = backend->property("answers").value<QObject *>();
        QObject *now = window->findChild<QObject *>(QStringLiteral("nowRadio"));
        QObject *oem = window->findChild<QObject *>(QStringLiteral("oemRadio"));
        QObject *fullname = window->findChild<QObject *>(QStringLiteral("fullname"));
        QVERIFY(answers && now && oem && fullname);
        const auto focused = [window]() {
            return window->property("activeFocusItem").value<QObject *>();
        };

        QVERIFY(QMetaObject::invokeMethod(now, "forceActiveFocus"));
        QTRY_COMPARE(focused(), now);
        QTest::keyClick(window, Qt::Key_Tab);
        QVERIFY2(focused() != oem, "the unchosen radio is a Tab stop of its own");
        QCOMPARE(focused(), fullname);
        QTest::keyClick(window, Qt::Key_Tab, Qt::ShiftModifier);
        QCOMPARE(focused(), now);

        QTest::keyClick(window, Qt::Key_Down);
        QCOMPARE(focused(), oem);
        QVERIFY(answers->property("oem").toBool());
        QVERIFY(oem->property("checked").toBool());
        QVERIFY(!now->property("checked").toBool());
        QTest::keyClick(window, Qt::Key_Tab, Qt::ShiftModifier);
        QVERIFY2(focused() != now, "the unchosen radio is a Tab stop of its own");
        QTest::keyClick(window, Qt::Key_Tab);
        QCOMPARE(focused(), oem);

        QTest::keyClick(window, Qt::Key_Up);
        QCOMPARE(focused(), now);
        QVERIFY(!answers->property("oem").toBool());
        QVERIFY(now->property("checked").toBool());
    }

    /* The Keyboard page from the source tree, in a window 800 by 752,
     * under a Backend whose keyboards are `keyboards` and whose answers
     * are `answers`. The page reads a row's layout by KeyboardModel's
     * role, which the application's QML module registers; this module is
     * the page's QML alone, so the type is registered under the module's
     * name. */
    static QWindow *loadKeyboardPage(QQmlApplicationEngine &engine, PageStrings &strings, const QTemporaryDir &dir, KeyboardModel &keyboards,
                                     Answers &answers)
    {
        qmlRegisterUncreatableType<KeyboardModel>("org.kdos.installer", 1, 0, "KeyboardModel",
                                                  QStringLiteral("The keyboard list belongs to the Backend"));
        const QString mod = dir.filePath(QStringLiteral("org/kdos/installer"));
        if (!QDir().mkpath(mod)) {
            qFatal("cannot make %s", qPrintable(mod));
        }
        const QString src = QStringLiteral(FIXTURES_DIR "/../../qml/");
        for (const char *f : {"WizardPage.qml", "KeyboardPage.qml"}) {
            if (!QFile::copy(src + QLatin1String(f), mod + QLatin1Char('/') + QLatin1String(f))) {
                qFatal("cannot copy %s", f);
            }
        }
        write(mod + QStringLiteral("/qmldir"),
              "module org.kdos.installer\n"
              "WizardPage 1.0 WizardPage.qml\n"
              "KeyboardPage 1.0 KeyboardPage.qml\n"
              "singleton Backend 1.0 Backend.qml\n");
        write(mod + QStringLiteral("/Backend.qml"),
              "pragma Singleton\n"
              "import QtQuick\n"
              "QtObject {\n"
              "    property var keyboards: testKeyboards\n"
              "    property QtObject answers: testAnswers\n"
              "    function applyLiveLayout(l, v) {}\n"
              "}\n");
        write(dir.filePath(QStringLiteral("main.qml")),
              "import QtQuick\n"
              "import QtQuick.Window\n"
              "import org.kdos.installer\n"
              "Window {\n"
              "    width: 800\n"
              "    height: 752\n"
              "    visible: true\n"
              "    KeyboardPage { anchors.fill: parent }\n"
              "}\n");
        engine.rootContext()->setContextObject(&strings);
        engine.rootContext()->setContextProperty(QStringLiteral("testKeyboards"), &keyboards);
        engine.rootContext()->setContextProperty(QStringLiteral("testAnswers"), &answers);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        if (engine.rootObjects().size() != 1) {
            return nullptr;
        }
        return qobject_cast<QWindow *>(engine.rootObjects().constFirst());
    }

    /* A view's delegate for row `row`, where the view has made one. */
    static QQuickItem *rowItem(QObject *view, int row)
    {
        QQuickItem *item = nullptr;
        QMetaObject::invokeMethod(view, "itemAtIndex", Q_RETURN_ARG(QQuickItem *, item), Q_ARG(int, row));
        return item;
    }

    /* A click in the middle of `item`. */
    static void clickOn(QWindow *window, QQuickItem *item)
    {
        const QPointF c = item->mapToScene(QPointF(item->width() / 2, item->height() / 2));
        QTest::mouseClick(window, Qt::LeftButton, {}, c.toPoint());
    }

    /* The Keyboard page's search: Alt with a letter types nothing into
     * it, a search that matches no layout says so where the list was, and
     * emptying the search comes back to the chosen layout. */
    void keyboardSearch()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        KeyboardModel keyboards;
        keyboards.parse(fixture("evdev.lst"));
        Answers answers;
        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadKeyboardPage(engine, strings, dir, keyboards, answers);
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));

        QObject *search = nullptr;
        for (QObject *o : window->findChildren<QObject *>()) {
            if (o->property("placeholderText").toString() == QStringLiteral("Search layouts…")) {
                search = o;
            }
        }
        QObject *list = window->findChild<QObject *>(QStringLiteral("layouts"));
        QObject *noMatch = window->findChild<QObject *>(QStringLiteral("noMatch"));
        QVERIFY(search && list && noMatch);
        QTRY_COMPARE(list->property("count").toInt(), 3);
        QVERIFY(!noMatch->property("visible").toBool());

        QVERIFY(QMetaObject::invokeMethod(search, "forceActiveFocus"));
        for (char c : {'g', 'e', 'r'}) {
            QTest::keyClick(window, c);
        }
        QTRY_COMPARE(list->property("count").toInt(), 1);
        QTest::keyClick(window, 'q', Qt::AltModifier);
        QTest::qWait(100);
        QCOMPARE(search->property("text").toString(), QStringLiteral("ger"));
        QCOMPARE(list->property("count").toInt(), 1);
        QVERIFY(!noMatch->property("visible").toBool());
        QTest::keyClick(window, 'Q', Qt::ShiftModifier);
        QCOMPARE(search->property("text").toString(), QStringLiteral("gerQ"));
        QTest::keyClick(window, Qt::Key_Backspace);
        QTest::keyClick(window, 'q');
        QCOMPARE(search->property("text").toString(), QStringLiteral("gerq"));
        QTRY_COMPARE(list->property("count").toInt(), 0);
        QTRY_VERIFY(noMatch->property("visible").toBool());
        QCOMPARE(noMatch->property("text").toString(), QStringLiteral("No layout matches “gerq”"));

        search->setProperty("text", QString());
        QTRY_COMPARE(list->property("count").toInt(), 3);
        QTRY_VERIFY(!noMatch->property("visible").toBool());
        // English (US), the chosen layout, is the second of the three in
        // the order of their descriptions.
        QTRY_COMPARE(list->property("currentIndex").toInt(), 1);
    }

    /* A click on a layout gives the list the keyboard as well as the
     * choice, and the keys then choose as they move: Up and Down a row,
     * Page Up and Page Down as many as the list shows whole, Home and End
     * the ends. */
    void keyboardListByPointerAndPages()
    {
        QByteArray lst = "! model\n  pc105           Generic 105-key PC\n\n! layout\n";
        for (int i = 0; i < 60; ++i) {
            lst += QByteArray("  l") + QByteArray::number(i).rightJustified(2, '0') + "             Layout "
                + QByteArray::number(i).rightJustified(2, '0') + "\n";
        }
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        KeyboardModel keyboards;
        keyboards.parse(lst);
        QCOMPARE(keyboards.rowCount(), 60);
        Answers answers;
        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadKeyboardPage(engine, strings, dir, keyboards, answers);
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));

        QObject *list = window->findChild<QObject *>(QStringLiteral("layouts"));
        QVERIFY(list);
        QTRY_COMPARE(list->property("count").toInt(), 60);
        const auto layout = [&answers]() {
            return answers.property("xkbLayout").toString();
        };
        QTRY_VERIFY(rowItem(list, 3));
        clickOn(window, rowItem(list, 3));
        QTRY_VERIFY(list->property("activeFocus").toBool());
        QCOMPARE(list->property("currentIndex").toInt(), 3);
        QCOMPARE(layout(), QStringLiteral("l03"));

        QTest::keyClick(window, Qt::Key_Up);
        QCOMPARE(list->property("currentIndex").toInt(), 2);
        QCOMPARE(layout(), QStringLiteral("l02"));
        QTest::keyClick(window, Qt::Key_PageDown);
        const int paged = list->property("currentIndex").toInt();
        QVERIFY2(paged > 3, qPrintable(QString::number(paged)));
        QCOMPARE(layout(), QStringLiteral("l%1").arg(paged, 2, 10, QLatin1Char('0')));
        QTest::keyClick(window, Qt::Key_PageUp);
        QCOMPARE(list->property("currentIndex").toInt(), 2);
        QTest::keyClick(window, Qt::Key_End);
        QCOMPARE(list->property("currentIndex").toInt(), 59);
        QCOMPARE(layout(), QStringLiteral("l59"));
        QTest::keyClick(window, Qt::Key_PageDown);
        QCOMPARE(list->property("currentIndex").toInt(), 59);
        QTest::keyClick(window, Qt::Key_Home);
        QCOMPARE(list->property("currentIndex").toInt(), 0);
        QCOMPARE(layout(), QStringLiteral("l00"));
        QTest::keyClick(window, Qt::Key_PageUp);
        QCOMPARE(list->property("currentIndex").toInt(), 0);
    }

    /* A filtered list entered by Tab: the frame lands on the chosen layout
     * when the filter keeps it and on the first match, which it chooses,
     * when the filter hides it; End then chooses the last match. A row the
     * list held before the filter is never framed unchosen. */
    void keyboardFilteredListByKeyboard()
    {
        QByteArray lst = "! model\n  pc105           Generic 105-key PC\n\n! layout\n";
        for (int i = 0; i < 60; ++i) {
            lst += QByteArray("  l") + QByteArray::number(i).rightJustified(2, '0') + "             Layout "
                + QByteArray::number(i).rightJustified(2, '0') + "\n";
        }
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        KeyboardModel keyboards;
        keyboards.parse(lst);
        Answers answers;
        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadKeyboardPage(engine, strings, dir, keyboards, answers);
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));

        QObject *search = nullptr;
        for (QObject *o : window->findChildren<QObject *>()) {
            if (o->property("placeholderText").toString() == QStringLiteral("Search layouts…")) {
                search = o;
            }
        }
        QObject *list = window->findChild<QObject *>(QStringLiteral("layouts"));
        QVERIFY(search && list);
        QTRY_COMPARE(list->property("count").toInt(), 60);
        const auto layout = [&answers]() {
            return answers.property("xkbLayout").toString();
        };
        /* Tab from the search field, past its clear button while it
         * holds text, to the list. */
        const auto tabToList = [window, list]() {
            for (int i = 0; i < 3 && !list->property("activeFocus").toBool(); ++i) {
                QTest::keyClick(window, Qt::Key_Tab);
            }
            return list->property("activeFocus").toBool();
        };
        const auto framed = [list]() {
            const int row = list->property("currentIndex").toInt();
            QQuickItem *item = row >= 0 ? rowItem(list, row) : nullptr;
            return item ? item->property("text").toString() : QString();
        };

        /* Layout 03 chosen from the list, then a filter that hides it. */
        QTRY_VERIFY(rowItem(list, 3));
        clickOn(window, rowItem(list, 3));
        QTRY_VERIFY(list->property("activeFocus").toBool());
        QCOMPARE(layout(), QStringLiteral("l03"));
        QVERIFY(QMetaObject::invokeMethod(search, "forceActiveFocus"));
        search->setProperty("text", QStringLiteral("Layout 5"));
        QTRY_COMPARE(list->property("count").toInt(), 10);
        QTest::qWait(50);
        QVERIFY(tabToList());
        QCOMPARE(list->property("currentIndex").toInt(), 0);
        QCOMPARE(framed(), QStringLiteral("Layout 50"));
        QCOMPARE(layout(), QStringLiteral("l50"));
        QTest::keyClick(window, Qt::Key_End);
        QCOMPARE(list->property("currentIndex").toInt(), 9);
        QCOMPARE(layout(), QStringLiteral("l59"));
        QTest::keyClick(window, Qt::Key_End);
        QCOMPARE(layout(), QStringLiteral("l59"));

        /* A filter that keeps the chosen layout: Tab frames it. */
        QVERIFY(QMetaObject::invokeMethod(search, "forceActiveFocus"));
        search->setProperty("text", QStringLiteral("Layout 59"));
        QTRY_COMPARE(list->property("count").toInt(), 1);
        search->setProperty("text", QStringLiteral("Layout 5"));
        QTRY_COMPARE(list->property("count").toInt(), 10);
        QTest::qWait(50);
        QVERIFY(tabToList());
        QCOMPARE(list->property("currentIndex").toInt(), 9);
        QCOMPARE(framed(), QStringLiteral("Layout 59"));
        QCOMPARE(layout(), QStringLiteral("l59"));
    }

    /* The Disk page from the source tree in a window 1000 by 900, under a
     * Backend whose answers are `answers` and whose probe is `probe`. */
    static QWindow *loadDiskPage(QQmlApplicationEngine &engine, PageStrings &strings, const QTemporaryDir &dir, Answers &answers,
                                 const QVariantMap &probe)
    {
        const QString mod = dir.filePath(QStringLiteral("org/kdos/installer"));
        if (!QDir().mkpath(mod)) {
            qFatal("cannot make %s", qPrintable(mod));
        }
        const QString src = QStringLiteral(FIXTURES_DIR "/../../qml/");
        for (const char *f : {"WizardPage.qml", "DiskPage.qml"}) {
            if (!QFile::copy(src + QLatin1String(f), mod + QLatin1Char('/') + QLatin1String(f))) {
                qFatal("cannot copy %s", f);
            }
        }
        write(mod + QStringLiteral("/qmldir"),
              "module org.kdos.installer\n"
              "WizardPage 1.0 WizardPage.qml\n"
              "DiskPage 1.0 DiskPage.qml\n"
              "singleton Backend 1.0 Backend.qml\n");
        write(mod + QStringLiteral("/Backend.qml"),
              "pragma Singleton\n"
              "import QtQuick\n"
              "QtObject {\n"
              "    readonly property QtObject answers: testAnswers\n"
              "    property var probe: testProbe\n"
              "    readonly property var plan: ({})\n"
              "    readonly property bool busy: false\n"
              "    readonly property bool partitionManagerRunning: false\n"
              "    readonly property bool partitionManagerAvailable: false\n"
              "    signal partitionManagerClosed()\n"
              "    function refreshProbe() {}\n"
              "    function checkPlan() {}\n"
              "    function lookAgain() {}\n"
              "    function openPartitionManager() {}\n"
              "    function formatSize(b, p) { return Math.round(b / 1048576) + \" MiB\"; }\n"
              "    function holds(d) { return \"Empty\"; }\n"
              "    function diskErased(p) { return \"\"; }\n"
              "    function onlyEsp(l) { return \"\"; }\n"
              "    function planForDisk(plan, n) { return n > 0 ? plan : \"wipe\"; }\n"
              "}\n");
        write(dir.filePath(QStringLiteral("main.qml")),
              "import QtQuick\n"
              "import QtQuick.Window\n"
              "import org.kdos.installer\n"
              "Window {\n"
              "    width: 1000\n"
              "    height: 900\n"
              "    visible: true\n"
              "    DiskPage { anchors.fill: parent }\n"
              "}\n");
        engine.rootContext()->setContextObject(&strings);
        engine.rootContext()->setContextProperty(QStringLiteral("testAnswers"), &answers);
        engine.rootContext()->setContextProperty(QStringLiteral("testProbe"), probe);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        if (engine.rootObjects().size() != 1) {
            return nullptr;
        }
        return qobject_cast<QWindow *>(engine.rootObjects().constFirst());
    }

    /* Four disks, the third of which cannot take the install; the first
     * holds one slot only. The live box store is 555 MiB. */
    static QVariantMap diskProbe()
    {
        const auto disk = [](const char *path, const char *model, bool fits, bool ab) {
            return QVariantMap{{QStringLiteral("path"), QLatin1String(path)},
                               {QStringLiteral("model"), QLatin1String(model)},
                               {QStringLiteral("bytes"), 64.0 * 1073741824},
                               {QStringLiteral("fits"), fits},
                               {QStringLiteral("ab_fits"), ab},
                               {QStringLiteral("problem"), fits ? QString() : QStringLiteral("it is the boot medium")},
                               {QStringLiteral("partitions"), QVariantList{}}};
        };
        return QVariantMap{{QStringLiteral("disks"),
                            QVariantList{disk("/dev/vda", "A", true, false), disk("/dev/vdb", "B", true, true),
                                         disk("/dev/vdc", "C", false, false), disk("/dev/vdd", "D", true, true)}},
                           {QStringLiteral("ab_need_bytes"), 31232.0 * 1048576},
                           {QStringLiteral("appbox_kb"), 555.0 * 1024},
                           {QStringLiteral("live"), true}};
    }

    /* The disk rows by pointer and keyboard: a click gives a row the
     * keyboard, Up and Down move it between the rows that can be chosen,
     * Home, End, Page Up and Page Down to the ends, without choosing; Space
     * chooses. */
    void diskRowsByKeyboard()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Answers answers;
        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadDiskPage(engine, strings, dir, answers, diskProbe());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));

        QList<QQuickItem *> radios;
        for (QQuickItem *item : drawn(window)) {
            if (item->inherits("QQuickRadioDelegate")) {
                radios << item;
            }
        }
        QCOMPARE(radios.size(), 4);
        std::sort(radios.begin(), radios.end(), [](QQuickItem *a, QQuickItem *b) {
            return a->mapToScene(QPointF()).y() < b->mapToScene(QPointF()).y();
        });
        const auto focused = [window]() {
            return window->property("activeFocusItem").value<QQuickItem *>();
        };
        clickOn(window, radios[0]);
        QTRY_COMPARE(focused(), radios[0]);
        QCOMPARE(answers.property("disk").toString(), QStringLiteral("/dev/vda"));
        QTest::keyClick(window, Qt::Key_Down);
        QCOMPARE(focused(), radios[1]);
        QVERIFY(radios[1]->property("visualFocus").toBool());
        QTest::keyClick(window, Qt::Key_Down);
        QCOMPARE(focused(), radios[3]);
        QTest::keyClick(window, Qt::Key_Down);
        QCOMPARE(focused(), radios[3]);
        QTest::keyClick(window, Qt::Key_Home);
        QCOMPARE(focused(), radios[0]);
        QTest::keyClick(window, Qt::Key_PageDown);
        QCOMPARE(focused(), radios[3]);
        QTest::keyClick(window, Qt::Key_PageUp);
        QCOMPARE(focused(), radios[0]);
        QTest::keyClick(window, Qt::Key_End);
        QCOMPARE(focused(), radios[3]);
        QTest::keyClick(window, Qt::Key_Up);
        QCOMPARE(focused(), radios[1]);
        QCOMPARE(answers.property("disk").toString(), QStringLiteral("/dev/vda"));
        QTest::keyClick(window, Qt::Key_Space);
        QCOMPARE(answers.property("disk").toString(), QStringLiteral("/dev/vdb"));
    }

    /* The unallocated space of a disk that holds Windows: Next waits while
     * kinstall says the install does not fit, the page says how Windows
     * makes room and what BitLocker asks for, and the answer file names the
     * plan. */
    void diskBeside()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVariantMap probe = diskProbe();
        QVariantList disks = probe.value(QStringLiteral("disks")).toList();
        const QVariantList parts{QVariantMap{{QStringLiteral("path"), QStringLiteral("/dev/vda1")},
                                             {QStringLiteral("fstype"), QStringLiteral("BitLocker")},
                                             {QStringLiteral("sectors"), 1024.0}}};
        QVariantMap full = disks.at(0).toMap();
        full[QStringLiteral("partitions")] = parts;
        full[QStringLiteral("windows")] = true;
        full[QStringLiteral("bitlocker")] = true;
        full[QStringLiteral("free")] = QVariantMap{{QStringLiteral("bytes"), 0},
                                                   {QStringLiteral("fits"), false},
                                                   {QStringLiteral("ab_fits"), false},
                                                   {QStringLiteral("problem"), QStringLiteral("/dev/vda has no unallocated space")}};
        disks[0] = full;
        QVariantMap room = disks.at(1).toMap();
        room[QStringLiteral("partitions")] = parts;
        room[QStringLiteral("windows")] = true;
        room[QStringLiteral("bitlocker")] = false;
        room[QStringLiteral("ab_fits")] = false;
        room[QStringLiteral("free")] = QVariantMap{{QStringLiteral("bytes"), 32.0 * 1073741824},
                                                   {QStringLiteral("fits"), true},
                                                   {QStringLiteral("ab_fits"), true},
                                                   {QStringLiteral("problem"), QVariant()}};
        disks[1] = room;
        probe[QStringLiteral("disks")] = disks;

        Answers answers;
        answers.setProperty("disk", QStringLiteral("/dev/vda"));
        answers.setProperty("swap", QStringLiteral("none"));
        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadDiskPage(engine, strings, dir, answers, probe);
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        const auto shown = [window](const char *name) {
            QObject *o = window->findChild<QObject *>(QLatin1String(name));
            return o && o->property("visible").toBool() ? o->property("text").toString() : QString();
        };
        QObject *page = nullptr;
        for (QObject *o : window->findChildren<QObject *>()) {
            if (o->metaObject()->indexOfProperty("besideProblem") >= 0) {
                page = o;
            }
        }
        QVERIFY(page);
        QVERIFY(shown("besideNote").isEmpty());
        answers.setProperty("plan", QStringLiteral("beside"));
        QTRY_COMPARE(shown("besideNote"), QStringLiteral("/dev/vda has no unallocated space."));
        QVERIFY(shown("shrinkAdvice").contains(QStringLiteral("Shrink Volume")));
        QVERIFY(shown("bitlockerNote").contains(QStringLiteral("recovery key")));
        QVERIFY(!page->property("complete").toBool());
        QCOMPARE(page->property("problem").toString(), QStringLiteral("/dev/vda has no unallocated space."));

        answers.setProperty("disk", QStringLiteral("/dev/vdb"));
        QTRY_VERIFY(shown("besideNote").contains(QStringLiteral("32768 MiB")));
        QVERIFY(shown("shrinkAdvice").isEmpty());
        QVERIFY(shown("bitlockerNote").isEmpty());
        QVERIFY(page->property("twoSlots").toBool());
        QVERIFY(page->property("complete").toBool());
        QVERIFY(answers.toText().contains(QStringLiteral("plan = beside\n")));
        QVERIFY(!answers.toText().contains(QStringLiteral("\nroot = ")));
    }

    /* A repair's answers name the system and what to do, and nothing an
     * install would write; the account goes only with a new password. */
    void repairAnswers()
    {
        Answers answers;
        answers.setProperty("disk", QStringLiteral("/dev/vda"));
        answers.setProperty("username", QStringLiteral("ann"));
        answers.setProperty("password", QStringLiteral("typed"));
        answers.setProperty("root", QStringLiteral("/dev/kdos/root_a"));
        answers.setProperty("plan", QStringLiteral("repair"));
        answers.setProperty("repair", QStringList{QStringLiteral("boot"), QStringLiteral("check")});
        QCOMPARE(answers.toText(),
                 QStringLiteral("plan = repair\nrepair = boot check\nroot = /dev/kdos/root_a\nluks_passphrase = \nreboot = 0\n"));
        answers.setProperty("repair", QStringList{QStringLiteral("password")});
        QVERIFY(answers.toText().contains(QStringLiteral("\nusername = ann\npassword = typed\n")));
        QVERIFY(!answers.toText().contains(QStringLiteral("disk = ")));
    }

    /* The Repair page over what `--dump repair` found: a locked disk, then
     * the two systems its passphrase showed. */
    void repairPage()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString mod = dir.filePath(QStringLiteral("org/kdos/installer"));
        QVERIFY(QDir().mkpath(mod));
        for (const char *f : {"WizardPage.qml", "RepairPage.qml"}) {
            QVERIFY(QFile::copy(QStringLiteral(FIXTURES_DIR "/../../qml/") + QLatin1String(f), mod + QLatin1Char('/') + QLatin1String(f)));
        }
        write(mod + QStringLiteral("/qmldir"),
              "module org.kdos.installer\n"
              "WizardPage 1.0 WizardPage.qml\n"
              "RepairPage 1.0 RepairPage.qml\n"
              "singleton Backend 1.0 Backend.qml\n");
        write(mod + QStringLiteral("/Backend.qml"),
              "pragma Singleton\n"
              "import QtQuick\n"
              "QtObject {\n"
              "    readonly property QtObject answers: testAnswers\n"
              "    property var repair: ({})\n"
              "    property int asked: 0\n"
              "    property bool one: false\n"
              "    readonly property bool busy: false\n"
              "    function refreshRepair() {\n"
              "        asked++;\n"
              "        if (answers.luksPassphrase === \"no answer\") {\n"
              "            return;\n"
              "        }\n"
              "        one = one || answers.luksPassphrase === \"one of two\";\n"
              "        repair = answers.luksPassphrase === \"open me\"\n"
              "            ? { systems: [{ root: \"/dev/kdos/root_a\", name: \"KDOS 0.4\", hostname: \"desk\", users: [\"ann\", \"bob\"] },\n"
              "                          { root: \"/dev/vdb2\", name: \"KDOS 0.3\", hostname: \"\", users: [] }], locked: [] }\n"
              "            : one\n"
              "            ? { systems: [{ root: \"/dev/vdb2\", name: \"KDOS 0.3\", hostname: \"\", users: [] }], locked: [\"/dev/vda3\"] }\n"
              "            : { systems: [], locked: [\"/dev/vda3\", \"/dev/vdb2\"] };\n"
              "    }\n"
              "}\n");
        write(dir.filePath(QStringLiteral("main.qml")),
              "import QtQuick\n"
              "import QtQuick.Window\n"
              "import org.kdos.installer\n"
              "Window {\n"
              "    width: 1000\n"
              "    height: 900\n"
              "    visible: true\n"
              "    readonly property int asked: Backend.asked\n"
              "    RepairPage { objectName: \"repairPage\"; anchors.fill: parent }\n"
              "}\n");
        Answers answers;
        answers.setProperty("plan", QStringLiteral("repair"));
        answers.setProperty("username", QStringLiteral("carol"));
        answers.setProperty("password", QStringLiteral("typed before"));
        QQmlApplicationEngine engine;
        PageStrings strings;
        engine.rootContext()->setContextObject(&strings);
        engine.rootContext()->setContextProperty(QStringLiteral("testAnswers"), &answers);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        QCOMPARE(engine.rootObjects().size(), 1);
        QObject *window = engine.rootObjects().constFirst();
        QObject *page = window->findChild<QObject *>(QStringLiteral("repairPage"));
        QVERIFY(page);
        const auto part = [window](const char *name) {
            return window->findChild<QObject *>(QLatin1String(name));
        };
        const auto problem = [page]() {
            return page->property("problem").toString();
        };
        QVERIFY(QMetaObject::invokeMethod(page, "entered"));
        QCOMPARE(window->property("asked").toInt(), 1);
        QVERIFY(problem().contains(QStringLiteral("Unlock")));
        QVERIFY(!page->property("complete").toBool());

        /* A wrong passphrase is named until the field changes. */
        part("passphrase")->setProperty("text", QStringLiteral("not it"));
        QVERIFY(problem().contains(QStringLiteral("Unlock")));
        QVERIFY(QMetaObject::invokeMethod(part("unlock"), "clicked"));
        QCOMPARE(window->property("asked").toInt(), 2);
        QCOMPARE(problem(), QStringLiteral("That passphrase does not open /dev/vda3."));

        /* A search that failed says nothing of the passphrase. */
        part("passphrase")->setProperty("text", QStringLiteral("no answer"));
        QVERIFY(QMetaObject::invokeMethod(part("unlock"), "clicked"));
        QVERIFY(problem().contains(QStringLiteral("Unlock")));

        /* One that opens a disk is right, though another stays locked; with
         * a system chosen, the next wrong one is answered by the field. */
        part("passphrase")->setProperty("text", QStringLiteral("one of two"));
        QVERIFY(QMetaObject::invokeMethod(part("unlock"), "clicked"));
        QVERIFY(page->property("complete").toBool());
        QVERIFY(!part("wrongPassphrase")->property("visible").toBool());
        part("passphrase")->setProperty("text", QStringLiteral("still not"));
        QVERIFY(QMetaObject::invokeMethod(part("unlock"), "clicked"));
        QVERIFY(part("wrongPassphrase")->property("visible").toBool());
        QCOMPARE(part("wrongPassphrase")->property("text").toString(), QStringLiteral("That passphrase does not open /dev/vda3."));

        part("passphrase")->setProperty("text", QStringLiteral("open me"));
        QVERIFY(!part("wrongPassphrase")->property("visible").toBool());
        QVERIFY(QMetaObject::invokeMethod(part("unlock"), "clicked"));
        QCOMPARE(window->property("asked").toInt(), 6);
        answers.setProperty("root", QStringLiteral("/dev/kdos/root_a"));
        QCOMPARE(answers.property("root").toString(), QStringLiteral("/dev/kdos/root_a"));
        QCOMPARE(answers.property("username").toString(), QStringLiteral("ann"));
        QCOMPARE(answers.property("repair").toStringList(), QStringList{QStringLiteral("boot")});
        QVERIFY(page->property("complete").toBool());

        const auto tick = [&part](const char *name, bool on) {
            part(name)->setProperty("checked", on);
            QMetaObject::invokeMethod(part(name), "toggled");
        };
        tick("bootCheck", false);
        QCOMPARE(problem(), QStringLiteral("Choose what to repair."));
        tick("passwordCheck", true);
        QCOMPARE(problem(), QStringLiteral("Choose a password."));
        part("password")->setProperty("text", QStringLiteral("new one"));
        part("again")->setProperty("text", QStringLiteral("new on"));
        QCOMPARE(problem(), QStringLiteral("The two passwords do not match."));
        part("again")->setProperty("text", QStringLiteral("new one"));
        QVERIFY(page->property("complete").toBool());
        QVERIFY(answers.toText().contains(QStringLiteral("repair = password\n")));
        QVERIFY(answers.toText().contains(QStringLiteral("password = new one\n")));

        answers.setProperty("root", QStringLiteral("/dev/vdb2"));
        QVERIFY(problem().contains(QStringLiteral("no account")));

        QVERIFY(QMetaObject::invokeMethod(page, "clear"));
        QCOMPARE(answers.property("username").toString(), QStringLiteral("carol"));
        QCOMPARE(answers.property("password").toString(), QStringLiteral("typed before"));
        QVERIFY(answers.property("luksPassphrase").toString().isEmpty());
        QVERIFY(answers.property("root").toString().isEmpty());
    }

    /* Welcome's Repair turns the wizard into the repair's steps, whose last
     * button starts it, and Back turns it into the install's again. */
    void wizardRepairSteps()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeWizard(dir);
        QQmlApplicationEngine engine;
        PageStrings strings;
        engine.rootContext()->setContextObject(&strings);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        QCOMPARE(engine.rootObjects().size(), 1);
        QObject *window = engine.rootObjects().constFirst();
        const auto item = [window](const char *name) {
            return window->findChild<QQuickItem *>(QLatin1String(name));
        };
        const auto steps = [window]() {
            return window->property("steps").value<QJSValue>().property(QStringLiteral("length")).toInt();
        };
        const int installSteps = steps();
        QVERIFY(item("WelcomePage")->isVisible());
        QVERIFY(QMetaObject::invokeMethod(item("WelcomePage"), "repair"));
        QTRY_VERIFY(item("RepairPage")->isVisible());
        QCOMPARE(steps(), 4);
        QCOMPARE(item("nextButton")->property("text").toString(), QStringLiteral("Repair"));
        QVERIFY(!window->property("canGoNext").toBool());
        QVERIFY(QMetaObject::invokeMethod(window, "stepBack"));
        QTRY_VERIFY(item("WelcomePage")->isVisible());
        QCOMPARE(steps(), installSteps);

        QVERIFY(QMetaObject::invokeMethod(item("WelcomePage"), "repair"));
        QTRY_VERIFY(item("RepairPage")->isVisible());
        QVERIFY(QMetaObject::invokeMethod(item("nextButton"), "clicked"));
        QTRY_VERIFY(item("InstallPage")->isVisible());
        QVERIFY(window->property("locked").toBool());
    }

    /* Two slots' need, on a disk that holds one: kinstall counts a kept
     * live box store in it, and before the account is named the page says
     * what the store would add. */
    void diskTwoSlotsNeedNamesStore()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Answers answers;
        answers.setProperty("disk", QStringLiteral("/dev/vda"));
        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadDiskPage(engine, strings, dir, answers, diskProbe());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        /* The message's own text: an InlineMessage draws it in a text
         * item shownTexts() does not read. */
        const auto need = [window]() {
            for (QQuickItem *item : drawn(window)) {
                const QString t = item->property("text").toString();
                if (item->isVisible() && t.startsWith(QStringLiteral("Two slots need"))) {
                    return t;
                }
            }
            return QString();
        };
        QTRY_VERIFY2(need().startsWith(QStringLiteral("Two slots need 31232 MiB, and 555 MiB more to keep the live session's boxed-app store, "
                                                      "which is kept when the account is named kdos; this disk gets one")),
                     qPrintable(need()));
        answers.setProperty("username", QStringLiteral("ada"));
        QTRY_VERIFY2(need().startsWith(QStringLiteral("Two slots need 31232 MiB; this disk gets one")), qPrintable(need()));
        answers.setProperty("username", QStringLiteral("kdos"));
        QTRY_VERIFY2(need().startsWith(QStringLiteral("Two slots need 31232 MiB; this disk gets one")), qPrintable(need()));
        answers.setProperty("username", QString());
        answers.setProperty("alienApps", false);
        QTRY_VERIFY2(need().startsWith(QStringLiteral("Two slots need 31232 MiB; this disk gets one")), qPrintable(need()));
    }

    /* The Applications tree is one Tab stop, the row the keyboard is on,
     * framed in the focus colour. Up and Down move between the rows shown,
     * Right expands a group and Left collapses it or goes to its group,
     * Space ticks; each row's accessible name says what it is, whether it
     * is ticked and why, and a row a ticked program needs stays ticked. */
    void appsByKeyboard()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const PathFront path(dir);
        Backend b(fakeKinstall(dir, "resolve.json"));
        QSignalSpy apps(&b, &Backend::appsChanged);
        b.refreshApps();
        QTRY_COMPARE_WITH_TIMEOUT(apps.count(), 2, 5000);

        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadAppsPage(engine, strings, dir, b, 1044, "({ binhost: true })");
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));

        const auto focused = [window]() {
            return window->property("activeFocusItem").value<QQuickItem *>();
        };
        const auto name = [](QQuickItem *item) {
            QObject *a = item ? accessible(item) : nullptr;
            return a ? a->property("name").toString() : QString();
        };
        const auto at = [&focused]() {
            return focused() ? focused()->objectName() : QString();
        };
        const auto inSearch = [](QQuickItem *item) {
            for (QQuickItem *up = item; up; up = up->parentItem()) {
                if (up->objectName() == QStringLiteral("search")) {
                    return true;
                }
            }
            return false;
        };

        /* The tree is one Tab stop, its current row: the TreeView itself
         * never holds the keyboard, there or after a filter rebuilds it. */
        QSet<QString> rows;
        for (int i = 0; i < 12; ++i) {
            QTest::keyClick(window, Qt::Key_Tab);
            QVERIFY2(at() != QStringLiteral("tree"), "the tree itself is a Tab stop");
            if (at().startsWith(QStringLiteral("row:"))) {
                rows.insert(at());
            }
        }
        QCOMPARE(rows, QSet<QString>{QStringLiteral("row:branch:native")});
        for (int i = 0; i < 12 && at() != QStringLiteral("search"); ++i) {
            QTest::keyClick(window, Qt::Key_Tab);
        }
        QCOMPARE(at(), QStringLiteral("search"));
        QTest::keyClick(window, Qt::Key_Tab);
        QCOMPARE(at(), QStringLiteral("row:branch:native"));
        QTest::keyClick(window, Qt::Key_Backtab, Qt::ShiftModifier);
        QCOMPARE(at(), QStringLiteral("search"));
        for (const char c : "krita") {
            if (c) {
                QTest::keyClick(window, c);
            }
        }
        QTRY_VERIFY(named(window, QStringLiteral("row:native:krita")));
        QTest::keyClick(window, Qt::Key_Tab);
        /* The search field's clear button is its own stop; the next is a row. */
        if (inSearch(focused())) {
            QTest::keyClick(window, Qt::Key_Tab);
        }
        QVERIFY2(at().startsWith(QStringLiteral("row:")), qPrintable(at()));
        for (int i = 0; i < 3 && at() != QStringLiteral("search"); ++i) {
            QTest::keyClick(window, Qt::Key_Backtab, Qt::ShiftModifier);
        }
        QCOMPARE(at(), QStringLiteral("search"));
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_Backspace);
        QTRY_VERIFY(!named(window, QStringLiteral("row:native:krita")));
        QTest::keyClick(window, Qt::Key_Tab);
        QCOMPARE(at(), QStringLiteral("row:branch:native"));
        QVERIFY(focused()->property("visualFocus").toBool());
        bool framed = false;
        for (QObject *c : focused()->children()) {
            QObject *border = c->property("border").value<QObject *>();
            framed |= border && border->property("width").toInt() == 2 && c->property("visible").toBool();
        }
        QVERIFY2(framed, "the row with the keyboard has no focus frame");

        QTest::keyClick(window, Qt::Key_Down);
        QCOMPARE(at(), QStringLiteral("row:native:graphics"));
        QCOMPARE(name(focused()), QStringLiteral("Graphics, photos and 3D, group, partly ticked, size unknown, collapsed"));
        QVERIFY(!named(window, QStringLiteral("row:native:krita")));
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(at(), QStringLiteral("row:native:graphics"));
        QTRY_VERIFY(named(window, QStringLiteral("row:native:krita")));
        QVERIFY(name(focused()).endsWith(QStringLiteral(", expanded")));
        QTest::keyClick(window, Qt::Key_Down);
        QCOMPARE(at(), QStringLiteral("row:native:gimp"));
        QCOMPARE(name(focused()), QStringLiteral("gimp, already in the system"));
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(focused()->property("checked").toBool());
        QTest::keyClick(window, Qt::Key_Down);
        QCOMPARE(at(), QStringLiteral("row:native:krita"));
        QVERIFY(name(focused()).startsWith(QStringLiteral("krita, not ticked, ")));
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(focused()->property("checked").toBool());
        QCOMPARE(b.answers()->property("ports").toStringList(), QStringList{QStringLiteral("krita")});

        /* Left goes to the group, and then collapses it. */
        QTest::keyClick(window, Qt::Key_Left);
        QCOMPARE(at(), QStringLiteral("row:native:graphics"));
        QTest::keyClick(window, Qt::Key_Left);
        QCOMPARE(at(), QStringLiteral("row:native:graphics"));
        QTRY_VERIFY(!named(window, QStringLiteral("row:native:krita")));
        QTest::keyClick(window, Qt::Key_Space);
        QCOMPARE(b.answers()->property("groups").toStringList(), (QStringList{QStringLiteral("graphics"), QStringLiteral("lang-ja")}));
        QVERIFY(b.answers()->property("ports").toStringList().isEmpty());

        /* A row a ticked program needs: Space leaves it ticked. */
        QSignalSpy resolved(&b, &Backend::resolutionChanged);
        QTRY_VERIFY_WITH_TIMEOUT(resolved.count() > 0 && !b.resolving(), 5000);
        for (int i = 0; i < 2; ++i) {
            QTest::keyClick(window, Qt::Key_Down);
        }
        QCOMPARE(at(), QStringLiteral("row:native:lang-ja"));
        QVERIFY(name(focused()).startsWith(QStringLiteral("Japanese input and fonts, group, ticked for the Japanese keyboard")));
        QTest::keyClick(window, Qt::Key_Right);
        for (int i = 0; i < 3; ++i) {
            QTest::keyClick(window, Qt::Key_Down);
        }
        QCOMPARE(at(), QStringLiteral("row:native:noto-cjk"));
        QCOMPARE(name(focused()), QStringLiteral("noto-cjk, ticked, needed by noto-cjk-prefer-ja, size unknown"));
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(focused()->property("checked").toBool());
        QCOMPARE(b.answers()->property("groups").toStringList(), (QStringList{QStringLiteral("graphics"), QStringLiteral("lang-ja")}));

        /* Tab leaves the tree and Shift+Tab comes back to the same row. */
        QTest::keyClick(window, Qt::Key_Tab);
        QVERIFY(!at().startsWith(QStringLiteral("row:")));
        QTest::keyClick(window, Qt::Key_Backtab, Qt::ShiftModifier);
        QCOMPARE(at(), QStringLiteral("row:native:noto-cjk"));
    }

    /* A click on a row gives it the keyboard; Page Up and Page Down move
     * the keyboard as many rows as the page shows, stopping at the ends. */
    void appsTreeByPointerAndPages()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const PathFront path(dir);
        Backend b(fakeKinstall(dir, "resolve.json"));
        QSignalSpy apps(&b, &Backend::appsChanged);
        b.refreshApps();
        QTRY_COMPARE_WITH_TIMEOUT(apps.count(), 2, 5000);

        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadAppsPage(engine, strings, dir, b, 1044, "({ binhost: true })");
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));
        QObject *page = named(window, QStringLiteral("page"));
        QObject *tree = named(window, QStringLiteral("tree"));
        QVERIFY(page && tree);
        const auto focused = [window]() {
            return window->property("activeFocusItem").value<QQuickItem *>();
        };

        QTRY_VERIFY(named(window, QStringLiteral("row:native:graphics")));
        QQuickItem *graphics = named(window, QStringLiteral("row:native:graphics"));
        clickOn(window, graphics);
        QTRY_COMPARE(focused(), graphics);
        const int start = page->property("currentRow").toInt();
        const int rows = tree->property("rows").toInt();
        const int step = qMax(1, int(page->property("availableHeight").toReal() / graphics->height()));
        QTest::keyClick(window, Qt::Key_PageDown);
        QTRY_COMPARE(page->property("currentRow").toInt(), qMin(start + step, rows - 1));
        QVERIFY(focused() && focused()->objectName().startsWith(QStringLiteral("row:")));
        QTest::keyClick(window, Qt::Key_PageDown);
        QTRY_COMPARE(page->property("currentRow").toInt(), qMin(start + 2 * step, rows - 1));
        QTest::keyClick(window, Qt::Key_PageUp);
        QTest::keyClick(window, Qt::Key_PageUp);
        QTest::keyClick(window, Qt::Key_PageUp);
        QTRY_COMPARE(page->property("currentRow").toInt(), 0);
        QCOMPARE(focused()->objectName(), QStringLiteral("row:branch:native"));
    }

    /* Where the "Will be installed" panel sits: beside the tree on a wide
     * window, under it on a 1024 x 768 screen and narrower, and in neither
     * case over the tree or past the page's edge. */
    void appsPanelPlacement_data()
    {
        QTest::addColumn<int>("px");
        QTest::addColumn<bool>("beside");
        QTest::newRow("1366") << 1366 << true;
        QTest::newRow("1280") << 1280 << true;
        QTest::newRow("installer's opening size") << 1044 << false;
        QTest::newRow("1024") << 1024 << false;
        QTest::newRow("900") << 900 << false;
    }

    void appsPanelPlacement()
    {
        QFETCH(int, px);
        QFETCH(bool, beside);

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const PathFront path(dir);
        Backend b(fakeKinstall(dir, "resolve.json"));
        QSignalSpy apps(&b, &Backend::appsChanged);
        b.refreshApps();
        QTRY_COMPARE_WITH_TIMEOUT(apps.count(), 2, 5000);

        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadAppsPage(engine, strings, dir, b, px, "({ binhost: true })");
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QQuickItem *page = named(window, QStringLiteral("page"));
        QQuickItem *tree = named(window, QStringLiteral("tree"));
        QQuickItem *panel = named(window, QStringLiteral("willInstall"));
        QVERIFY(page && tree && panel);
        const auto rect = [](QQuickItem *item) {
            return item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
        };
        QTRY_VERIFY(tree->height() > 0 && panel->height() > 0);
        const QRectF t = rect(tree);
        const QRectF p = rect(panel);
        const QRectF pg = rect(page);
        const QString where = QStringLiteral("tree %1,%2 %3x%4, panel %5,%6 %7x%8")
                                  .arg(t.x()).arg(t.y()).arg(t.width()).arg(t.height())
                                  .arg(p.x()).arg(p.y()).arg(p.width()).arg(p.height());
        QVERIFY2(!t.intersects(p), qPrintable(where));
        QVERIFY2(p.right() <= pg.right() + 0.5 && t.right() <= pg.right() + 0.5, qPrintable(where));
        if (beside) {
            QVERIFY2(p.left() >= t.right(), qPrintable(where));
            QVERIFY2(qAbs(p.top() - t.top()) < tree->height(), qPrintable(where));
        } else {
            QVERIFY2(p.top() >= t.bottom(), qPrintable(where));
        }
    }

    /* The panel's height. Beside the tree it is as tall as the page's view
     * leaves it, its list taking what the rest of it does not, and it
     * stays in the view while the page scrolls the tree under it, the
     * totals with it. Under the tree its list is kept to the cap it has
     * there, so the totals follow close below. */
    void appsPanelHeight()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const PathFront path(dir);
        Backend b(fakeKinstall(dir, "resolve-many.json"));
        QSignalSpy apps(&b, &Backend::appsChanged);
        QSignalSpy resolved(&b, &Backend::resolutionChanged);
        b.refreshApps();
        QTRY_COMPARE_WITH_TIMEOUT(apps.count(), 2, 5000);
        b.appTree()->toggle(row(*b.appTree(), "kde-games"));
        QTRY_VERIFY_WITH_TIMEOUT(resolved.count() > 0 && !b.resolving(), 5000);
        const auto rect = [](QQuickItem *item) {
            return item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
        };

        qreal capped = 0;
        for (const int px : {1024, 1366}) {
            QTemporaryDir pages;
            QVERIFY(pages.isValid());
            QQmlApplicationEngine engine;
            PageStrings strings;
            QWindow *window = loadAppsPage(engine, strings, pages, b, px, "({ binhost: true })");
            QVERIFY(window);
            QVERIFY(QTest::qWaitForWindowExposed(window));
            QQuickItem *page = named(window, QStringLiteral("page"));
            QQuickItem *panel = named(window, QStringLiteral("willInstall"));
            QQuickItem *list = named(window, QStringLiteral("packages"));
            QQuickItem *tree = named(window, QStringLiteral("tree"));
            QVERIFY(page && panel && list && tree);
            QTRY_COMPARE(list->property("count").toInt(), 44);
            QTRY_VERIFY(list->height() > 0);
            if (px == 1024) {
                capped = list->height();
                QVERIFY2(list->property("contentHeight").toReal() > capped, "44 packages fit under the cap");
                continue;
            }
            /* Grow the tree past the view, so the page scrolls. */
            QMetaObject::invokeMethod(tree, "expandRecursively");
            auto *view = qobject_cast<QQuickItem *>(page->property("contentItem").value<QObject *>());
            QVERIFY(view);
            QTRY_VERIFY(view->property("contentHeight").toReal() > view->height() + 100);

            const QRectF pg = rect(page);
            QTRY_VERIFY2(list->height() > capped + 100, qPrintable(QStringLiteral("list %1 high, %2 under the tree").arg(list->height()).arg(capped)));
            QTRY_VERIFY2(rect(panel).bottom() <= pg.bottom() + 0.5,
                         qPrintable(QStringLiteral("panel ends at %1, the page at %2").arg(rect(panel).bottom()).arg(pg.bottom())));
            QVERIFY2(rect(panel).bottom() > pg.bottom() - 100,
                     qPrintable(QStringLiteral("panel ends at %1, the page at %2").arg(rect(panel).bottom()).arg(pg.bottom())));

            view->setProperty("contentY", view->property("contentHeight").toReal() - view->height());
            QTRY_VERIFY2(rect(panel).top() >= pg.top() - 0.5 && rect(panel).bottom() <= pg.bottom() + 0.5,
                         qPrintable(QStringLiteral("scrolled, the panel is at %1..%2, the page %3..%4")
                                        .arg(rect(panel).top()).arg(rect(panel).bottom()).arg(pg.top()).arg(pg.bottom())));
            QVERIFY(rect(panel).left() >= rect(tree).right());
        }
    }

    /* Beside the tree, a panel whose boxed picks leave its list no room in
     * the view is taller than the view: its totals still come into view,
     * inside the panel, once the page is scrolled to its end. */
    void appsPanelTotalsReachable()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const PathFront path(dir);
        Backend b(fakeKinstall(dir, "resolve-many-boxed.json"));
        QSignalSpy apps(&b, &Backend::appsChanged);
        QSignalSpy resolved(&b, &Backend::resolutionChanged);
        b.refreshApps();
        QTRY_COMPARE_WITH_TIMEOUT(apps.count(), 2, 5000);
        b.appTree()->toggle(row(*b.appTree(), "kde-games"));
        QTRY_VERIFY_WITH_TIMEOUT(resolved.count() > 0 && !b.resolving(), 5000);
        const auto rect = [](QQuickItem *item) {
            return item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
        };

        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadAppsPage(engine, strings, dir, b, 1366, "({ binhost: true })");
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QQuickItem *page = named(window, QStringLiteral("page"));
        QQuickItem *panel = named(window, QStringLiteral("willInstall"));
        QQuickItem *list = named(window, QStringLiteral("packages"));
        QQuickItem *tree = named(window, QStringLiteral("tree"));
        QQuickItem *free = named(window, QStringLiteral("freeAfter"));
        QVERIFY(page && panel && list && tree && free);
        QTRY_COMPARE(list->property("count").toInt(), 44);
        QMetaObject::invokeMethod(tree, "expandRecursively");
        auto *view = qobject_cast<QQuickItem *>(page->property("contentItem").value<QObject *>());
        QVERIFY(view);
        QTRY_VERIFY(view->property("contentHeight").toReal() > view->height() + 100);
        QVERIFY(list->height() > 0);

        view->setProperty("contentY", view->property("contentHeight").toReal() - view->height());
        const QRectF pg = rect(page);
        QTRY_VERIFY2(rect(free).bottom() <= rect(panel).bottom() + 0.5 && rect(free).top() >= pg.top() - 0.5 && rect(free).bottom() <= pg.bottom() + 0.5,
                     qPrintable(QStringLiteral("free after at %1..%2, the panel ends at %3, the page %4..%5")
                                    .arg(rect(free).top()).arg(rect(free).bottom()).arg(rect(panel).bottom()).arg(pg.top()).arg(pg.bottom())));
        QVERIFY(rect(panel).left() >= rect(tree).right());
    }

    /* The "Will be installed" list is one Tab stop, framed while it holds
     * the keyboard: Up and Down move a package at a time, Page Up and Page
     * Down a list's height, Home and End to the ends, and the package the
     * keyboard is on is scrolled into the list and the page, with its name,
     * version, reason and size as its accessible name. Past the list the
     * next Tab leaves it. */
    void appsPackagesByKeyboard()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const PathFront path(dir);
        Backend b(fakeKinstall(dir, "resolve-many.json"));
        QSignalSpy apps(&b, &Backend::appsChanged);
        QSignalSpy resolved(&b, &Backend::resolutionChanged);
        b.refreshApps();
        QTRY_COMPARE_WITH_TIMEOUT(apps.count(), 2, 5000);
        b.appTree()->toggle(row(*b.appTree(), "kde-games"));
        QTRY_VERIFY_WITH_TIMEOUT(resolved.count() > 0 && !b.resolving(), 5000);

        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadAppsPage(engine, strings, dir, b, 1366, "({ binhost: true })");
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));
        QQuickItem *list = named(window, QStringLiteral("packages"));
        QVERIFY(list);
        QTRY_COMPARE(list->property("count").toInt(), 44);

        const auto focused = [window]() {
            return window->property("activeFocusItem").value<QQuickItem *>();
        };
        const auto inList = [list](QQuickItem *item) {
            for (QQuickItem *up = item; up; up = up->parentItem()) {
                if (up == list) {
                    return true;
                }
            }
            return false;
        };
        const auto name = [&focused]() {
            QObject *a = focused() ? accessible(focused()) : nullptr;
            return a ? a->property("name").toString() : QString();
        };
        const auto rect = [](QQuickItem *item) {
            return item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
        };
        /* The package with the keyboard lies inside the list's viewport and
         * the window's. */
        const auto shown = [&]() {
            QQuickItem *f = focused();
            if (!f || !inList(f) || f == list) {
                return false;
            }
            const QRectF r = rect(f);
            const QRectF l = rect(list);
            return r.top() >= l.top() - 0.5 && r.bottom() <= l.bottom() + 0.5 && r.top() >= -0.5 && r.bottom() <= window->height() + 0.5;
        };

        int tabs = 0;
        while (!inList(focused()) && tabs < 40) {
            QTest::keyClick(window, Qt::Key_Tab);
            ++tabs;
        }
        QVERIFY2(inList(focused()), "Tab never reaches the package list");
        QVERIFY(name().startsWith(QStringLiteral("kbounce 25.12.0-1, picked in kde-games, ")));
        QObject *frame = list->property("highlightItem").value<QObject *>();
        QVERIFY2(frame && frame->property("visible").toBool(), "the package with the keyboard has no focus frame");
        QTRY_VERIFY(shown());

        QTest::keyClick(window, Qt::Key_Down);
        QVERIFY(name().startsWith(QStringLiteral("kgoldrunner 25.12.0-1, ")));
        QTest::keyClick(window, Qt::Key_End);
        QVERIFY(name().startsWith(QStringLiteral("libvorbis 1.0-1, needed by kbounce, kgoldrunner, ")));
        QTRY_VERIFY(shown());
        QTest::keyClick(window, Qt::Key_PageUp);
        const int up = list->property("currentIndex").toInt();
        QVERIFY2(up > 0 && up < 42, qPrintable(QString::number(up)));
        QTRY_VERIFY(shown());
        QTest::keyClick(window, Qt::Key_Home);
        QVERIFY(name().startsWith(QStringLiteral("kbounce 25.12.0-1, ")));
        QTest::keyClick(window, Qt::Key_PageDown);
        QCOMPARE(list->property("currentIndex").toInt(), 43 - up);
        QTRY_VERIFY(shown());
        QTest::keyClick(window, Qt::Key_Up);
        QCOMPARE(list->property("currentIndex").toInt(), 42 - up);

        QTest::keyClick(window, Qt::Key_Tab);
        QVERIFY(!inList(focused()));
        QVERIFY(!frame->property("visible").toBool());
    }

    /* The Look page's accent cards: one radio group under one Tab stop, the
     * chosen card; the arrow keys move between the cards and leave the
     * answer alone, Space and Enter choose the focused one, and the next
     * Tab leaves the group. */
    void lookByKeyboard()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString mod = dir.filePath(QStringLiteral("org/kdos/installer"));
        QVERIFY(QDir().mkpath(mod));
        const QString src = QStringLiteral(FIXTURES_DIR "/../../qml/");
        for (const char *f : {"WizardPage.qml", "LookPage.qml"}) {
            QVERIFY(QFile::copy(src + QLatin1String(f), mod + QLatin1Char('/') + QLatin1String(f)));
        }
        write(mod + QStringLiteral("/qmldir"),
              "module org.kdos.installer\n"
              "WizardPage 1.0 WizardPage.qml\n"
              "LookPage 1.0 LookPage.qml\n"
              "singleton Backend 1.0 Backend.qml\n");
        write(mod + QStringLiteral("/Backend.qml"),
              "pragma Singleton\n"
              "import QtQuick\n"
              "QtObject {\n"
              "    property var look: ({ accents: [{ name: \"bone\", lookandfeel: \"\", default: true },\n"
              "        { name: \"phosphor\", lookandfeel: \"\" }, { name: \"amber\", lookandfeel: \"\" }] })\n"
              "    property QtObject answers: QtObject {\n"
              "        property string theme: \"bone\"\n"
              "        property string desk: \"kdos\"\n"
              "    }\n"
              "    function refreshLook() {}\n"
              "    function accentColors(n) { return ({}); }\n"
              "    function accentPreview(l) { return \"\"; }\n"
              "    function accentLabel(n) { return n.charAt(0).toUpperCase() + n.slice(1); }\n"
              "    function deskTitle(n) { return n; }\n"
              "}\n");
        write(dir.filePath(QStringLiteral("main.qml")),
              "import QtQuick\n"
              "import QtQuick.Window\n"
              "import org.kde.kirigami as Kirigami\n"
              "import org.kdos.installer\n"
              "Window {\n"
              "    width: Kirigami.Units.gridUnit * 58\n"
              "    height: 752\n"
              "    visible: true\n"
              "    property string theme: Backend.answers.theme\n"
              "    LookPage { x: Kirigami.Units.gridUnit * 11; width: parent.width - x; height: parent.height }\n"
              "}\n");

        QQmlApplicationEngine engine;
        PageStrings strings;
        engine.rootContext()->setContextObject(&strings);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));

        const auto focused = [window]() {
            return window->property("activeFocusItem").value<QObject *>();
        };
        const auto name = [](QObject *item) {
            QObject *a = item ? accessible(item) : nullptr;
            return a ? a->property("name").toString() : QString();
        };
        const auto isCard = [](QObject *item) {
            QObject *a = item ? accessible(item) : nullptr;
            return a && a->property("role").toInt() == QAccessible::RadioButton;
        };

        /* Every Tab stop before the desk rows: exactly one is a card. */
        QStringList cards;
        QObject *card = nullptr;
        for (int i = 0; i < 8; ++i) {
            QTest::keyClick(window, Qt::Key_Tab);
            QObject *f = focused();
            QVERIFY(f);
            if (f->property("text").toString().startsWith(QStringLiteral("kdos"))) {
                break;
            }
            if (isCard(f)) {
                QVERIFY(f->property("visualFocus").toBool());
                cards << name(f);
                card = card ? card : f;
            }
        }
        QCOMPARE(cards, QStringList{QStringLiteral("Bone accent")});
        QVERIFY(card->property("checked").toBool());
        QObject *grid = card->property("parent").value<QObject *>();
        QVERIFY(grid && accessible(grid));
        QCOMPARE(accessible(grid)->property("role").toInt(), int(QAccessible::Grouping));
        QCOMPARE(name(grid), QStringLiteral("Accents"));

        /* Back onto the group from the desk rows, then across it. */
        QTest::keyClick(window, Qt::Key_Backtab, Qt::ShiftModifier);
        QCOMPARE(name(focused()), QStringLiteral("Bone accent"));
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(name(focused()), QStringLiteral("Phosphor accent"));
        QVERIFY(!focused()->property("checked").toBool());
        QCOMPARE(window->property("theme").toString(), QStringLiteral("bone"));
        QTest::keyClick(window, Qt::Key_Space);
        QCOMPARE(window->property("theme").toString(), QStringLiteral("phosphor"));
        QVERIFY(focused()->property("checked").toBool());
        QVERIFY(!card->property("checked").toBool());

        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(name(focused()), QStringLiteral("Amber accent"));
        QTest::keyClick(window, Qt::Key_Return);
        QCOMPARE(window->property("theme").toString(), QStringLiteral("amber"));
        QVERIFY(focused()->property("checked").toBool());

        /* Enter on a card a click unchecked before: it is checked again. */
        QTest::keyClick(window, Qt::Key_Left);
        QTest::keyClick(window, Qt::Key_Return);
        QCOMPARE(window->property("theme").toString(), QStringLiteral("phosphor"));
        QVERIFY(focused()->property("checked").toBool());
        QTest::keyClick(window, Qt::Key_Right);
        QVERIFY(!focused()->property("checked").toBool());

        /* The next Tab leaves the group, from the chosen card and from one
         * the arrows reached, Right from the last card wrapping to the
         * first, which lies before the chosen one. */
        QTest::keyClick(window, Qt::Key_Left);
        QCOMPARE(name(focused()), QStringLiteral("Phosphor accent"));
        QTest::keyClick(window, Qt::Key_Tab);
        QVERIFY(!isCard(focused()));
        QTest::keyClick(window, Qt::Key_Backtab, Qt::ShiftModifier);
        QCOMPARE(name(focused()), QStringLiteral("Phosphor accent"));
        QTest::keyClick(window, Qt::Key_Right);
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(name(focused()), QStringLiteral("Bone accent"));
        QTest::keyClick(window, Qt::Key_Tab);
        QVERIFY(!isCard(focused()));
        QTest::keyClick(window, Qt::Key_Backtab, Qt::ShiftModifier);
        QCOMPARE(name(focused()), QStringLiteral("Phosphor accent"));
        QTest::keyClick(window, Qt::Key_Left);
        QTest::keyClick(window, Qt::Key_Backtab, Qt::ShiftModifier);
        QVERIFY(!isCard(focused()));
    }

    /* The wizard window, with stand-in pages: Alt+Q in a text field leaves
     * the window and its answers alone; closing it past Welcome asks first,
     * the prompt focused on Keep Going, and Tab then Space on Quit closes
     * it; on Welcome it closes at once; and during an install the prompt
     * says the window stays open. */
    void quitAsks()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeWizard(dir);

        QQmlApplicationEngine engine;
        PageStrings strings;
        engine.rootContext()->setContextObject(&strings);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        const auto show = [window] {
            window->show();
            window->requestActivate();
            return QTest::qWaitForWindowActive(window);
        };
        QVERIFY(show());
        QObject *leave = window->findChild<QObject *>(QStringLiteral("leaveDialog"));
        QObject *quit = window->findChild<QObject *>(QStringLiteral("quitDialog"));
        QObject *search = window->findChild<QObject *>(QStringLiteral("search"));
        QVERIFY(leave && quit && search);
        const auto go = [window](int index) {
            return QMetaObject::invokeMethod(window, "go", Q_ARG(QVariant, index));
        };

        /* Welcome: nothing to lose, so the window closes at once. */
        window->close();
        QTRY_VERIFY(!window->isVisible());
        QVERIFY(!leave->property("opened").toBool());
        QVERIFY(show());

        /* Keyboard, typing in the search field: Alt+Q does nothing. */
        QVERIFY(go(1));
        QVERIFY(QMetaObject::invokeMethod(search, "forceActiveFocus"));
        QTest::keyClick(window, Qt::Key_Q, Qt::AltModifier);
        QTest::qWait(200);
        QVERIFY2(window->isVisible(), "Alt+Q closed the installer");
        QVERIFY(!leave->property("visible").toBool());

        /* Disk: closing asks; Return does not close the window. */
        QVERIFY(go(2));
        window->close();
        QTRY_VERIFY(leave->property("opened").toBool());
        QVERIFY(window->isVisible());
        QCOMPARE(leave->property("title").toString(), QStringLiteral("Leave the installer?"));
        QObject *focus = window->property("activeFocusItem").value<QObject *>();
        QVERIFY(focus);
        QCOMPARE(focus->property("text").toString(), QStringLiteral("Keep Going"));
        QTest::keyClick(window, Qt::Key_Return);
        QTest::qWait(200);
        QVERIFY2(window->isVisible(), "Return in the leave prompt closed the installer");
        QVERIFY(QMetaObject::invokeMethod(leave, "close"));
        QTRY_VERIFY(!leave->property("visible").toBool());

        /* Closing again, then Tab to Quit and Space: the window goes. */
        window->close();
        QTRY_VERIFY(leave->property("opened").toBool());
        QTest::keyClick(window, Qt::Key_Tab);
        focus = window->property("activeFocusItem").value<QObject *>();
        QVERIFY(focus);
        QCOMPARE(focus->property("text").toString(), QStringLiteral("Quit"));
        QTest::keyClick(window, Qt::Key_Space);
        QTRY_VERIFY(!window->isVisible());
        QVERIFY(window->setProperty("closeAnyway", false));

        /* Back on Welcome after reaching Disk: the answers are still held,
         * so closing asks. */
        QVERIFY(show());
        QVERIFY(go(0));
        window->close();
        QTRY_VERIFY2(leave->property("opened").toBool(), "Welcome after Disk closed without asking");
        QVERIFY(window->isVisible());
        QVERIFY(QMetaObject::invokeMethod(leave, "close"));
        QTRY_VERIFY(!leave->property("visible").toBool());

        /* During an install that has started: the window stays. */
        QObject *backend = engine.singletonInstance<QObject *>("org.kdos.installer", "Backend");
        QVERIFY(backend);
        backend->setProperty("installing", true);
        backend->property("events").value<QObject *>()->setProperty("started", true);
        QVERIFY(go(8));
        window->close();
        QTRY_VERIFY(quit->property("opened").toBool());
        QVERIFY(window->isVisible());
        QVERIFY(!leave->property("visible").toBool());
        QCOMPARE(quit->property("subtitle").toString(),
                 QStringLiteral("The window stays open until the install ends: the disk is still being written, and its log is /var/log/kinstall.log."));
    }

    /* The reason beside Quit is announced only once settled: not while the
     * Backend is busy, so a probe's passing text is never spoken and the
     * reason it ends on is, within 800 ms of the probe ending; never within
     * 1500 ms of the last announcement, where Orca would drop it; and not
     * twice in a row on one page. */
    void problemAnnounced()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeWizard(dir);

        QQmlApplicationEngine engine;
        PageStrings strings;
        engine.rootContext()->setContextObject(&strings);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        window->show();
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));
        QObject *backend = engine.singletonInstance<QObject *>("org.kdos.installer", "Backend");
        QObject *welcome = window->findChild<QObject *>(QStringLiteral("WelcomePage"));
        QObject *problem = window->findChild<QObject *>(QStringLiteral("problem"));
        QVERIFY(backend && welcome && problem);
        const auto spoken = [problem] {
            return problem->property("spokenText").toString();
        };

        const QString looking = QStringLiteral("Looking at this computer's disks…");
        const QString nodisk = QStringLiteral("No disk was found to install on.");
        backend->setProperty("busy", true);
        welcome->setProperty("problem", looking);
        welcome->setProperty("complete", false);
        QTest::qWait(1200);
        QCOMPARE(problem->property("text").toString(), looking);
        QCOMPARE(spoken(), QString());

        QElapsedTimer clock;
        clock.start();
        welcome->setProperty("problem", nodisk);
        QTest::qWait(50);
        backend->setProperty("busy", false);
        QTRY_COMPARE_WITH_TIMEOUT(spoken(), nodisk, 2000);
        QVERIFY(clock.elapsed() >= 800);
        const qreal first = problem->property("lastSpoken").toReal();

        /* A second reason soon after waits out the gap. */
        clock.restart();
        welcome->setProperty("problem", QStringLiteral("Other reason."));
        QTRY_COMPARE_WITH_TIMEOUT(spoken(), QStringLiteral("Other reason."), 3000);
        QVERIFY2(problem->property("lastSpoken").toReal() - first >= 1500, "two announcements within 1500 ms");

        /* Away and back to the reason just spoken: not spoken again. */
        const qreal second = problem->property("lastSpoken").toReal();
        welcome->setProperty("problem", QStringLiteral("Passing."));
        QTest::qWait(100);
        welcome->setProperty("problem", QStringLiteral("Other reason."));
        QTest::qWait(2500);
        QCOMPARE(problem->property("lastSpoken").toReal(), second);
    }

    /* Quit's description is the reason Next is held back, read when the
     * focus lands on it. While Quit has the focus it holds still, with no
     * description change sent for it, since Orca speaks one on the focused
     * object at once, ahead of the settled announcement; once the focus
     * has gone it catches up. */
    void reasonHeldWhileFocused()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeWizard(dir);

        QQmlApplicationEngine engine;
        PageStrings strings;
        engine.rootContext()->setContextObject(&strings);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        window->show();
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));
        QObject *welcome = window->findChild<QObject *>(QStringLiteral("WelcomePage"));
        auto *quit = window->findChild<QQuickItem *>(QStringLiteral("quitButton"));
        QVERIFY(welcome && quit);
        QObject *a = accessible(quit);
        QVERIFY(a);

        const QString first = QStringLiteral("Looking at this computer's disks…");
        const QString second = QStringLiteral("No disk was found to install on.");
        welcome->setProperty("problem", first);
        welcome->setProperty("complete", false);
        QTRY_COMPARE(a->property("description").toString(), first);

        quit->forceActiveFocus();
        QTRY_VERIFY(quit->hasActiveFocus());
        A11yCapture told;
        welcome->setProperty("problem", second);
        QTest::qWait(300);
        QVERIFY2(!told.described.contains(QPointer<QObject>(quit)), "Quit's description changed while it had the focus");
        QCOMPARE(a->property("description").toString(), first);

        /* On to Keyboard, whose reason is the same, and into its field. */
        QObject *keyboard = window->findChild<QObject *>(QStringLiteral("KeyboardPage"));
        QVERIFY(keyboard);
        keyboard->setProperty("problem", second);
        keyboard->setProperty("complete", false);
        QVERIFY(QMetaObject::invokeMethod(window, "go", Q_ARG(QVariant, 1)));
        QCOMPARE(a->property("description").toString(), first);
        auto *search = window->findChild<QQuickItem *>(QStringLiteral("search"));
        QVERIFY(search);
        search->forceActiveFocus();
        QTRY_VERIFY(!quit->hasActiveFocus());
        QTRY_COMPARE(a->property("description").toString(), second);
    }

    /* A page change is announced as the page's heading and its step,
     * since Next leaves the focus where it was; the new page's reason
     * follows at least 1500 ms later, and a page changed again within
     * 1500 ms of the last announcement waits out the rest of the gap. */
    void pageAnnounced()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeWizard(dir);

        QQmlApplicationEngine engine;
        PageStrings strings;
        engine.rootContext()->setContextObject(&strings);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        window->show();
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));
        QObject *keyboard = window->findChild<QObject *>(QStringLiteral("KeyboardPage"));
        QObject *problem = window->findChild<QObject *>(QStringLiteral("problem"));
        QVERIFY(keyboard && problem);
        QCOMPARE(problem->property("spokenHeading").toString(), QString());

        const QString reason = QStringLiteral("Choose a keyboard layout.");
        keyboard->setProperty("problem", reason);
        keyboard->setProperty("complete", false);
        QVERIFY(QMetaObject::invokeMethod(window, "go", Q_ARG(QVariant, 1)));
        QCOMPARE(problem->property("spokenHeading").toString(), QStringLiteral("Keyboard, step 2 of 10"));
        const qreal heading = problem->property("lastSpoken").toReal();
        QVERIFY(heading > 0);
        QTRY_COMPARE_WITH_TIMEOUT(problem->property("spokenText").toString(), reason, 3000);
        const qreal spoken = problem->property("lastSpoken").toReal();
        QVERIFY2(spoken - heading >= 1500, "the reason came within 1500 ms of the page change");

        QVERIFY(QMetaObject::invokeMethod(window, "go", Q_ARG(QVariant, 2)));
        QCOMPARE(problem->property("spokenHeading").toString(), QStringLiteral("Keyboard, step 2 of 10"));
        QTRY_COMPARE_WITH_TIMEOUT(problem->property("spokenHeading").toString(), QStringLiteral("Disk, step 3 of 10"), 3000);
        QVERIFY2(problem->property("lastSpoken").toReal() - spoken >= 1500, "the page change came within 1500 ms of the reason");
    }

    /* Every announcement a screen reader was told, in order, each at
     * least 1500 ms after the one before: Orca drops one that comes close
     * behind another. The capture's clock and the window's Date.now() tick
     * apart, so a gap may read a few milliseconds short of the window's. */
    static void checkSpokenApart(const A11yCapture &told, const QStringList &expected)
    {
        QCOMPARE(told.texts(), expected);
        for (qsizetype i = 1; i < told.said.size(); ++i) {
            const qint64 gap = told.said.at(i).at - told.said.at(i - 1).at;
            QVERIFY2(gap >= 1490,
                     qPrintable(QStringLiteral("\"%1\" came %2 ms after \"%3\"").arg(told.said.at(i).text).arg(gap).arg(told.said.at(i - 1).text)));
        }
    }

    /* The wizard window with the real Install and Done pages, fed by
     * `stream`, shown and active. */
    static QWindow *loadRealInstall(QQmlApplicationEngine &engine, PageStrings &strings, const QTemporaryDir &dir, EventStream &stream)
    {
        writeWizard(dir, true);
        engine.rootContext()->setContextObject(&strings);
        engine.rootContext()->setContextProperty(QStringLiteral("installStream"), &stream);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        if (engine.rootObjects().size() != 1) {
            return nullptr;
        }
        auto *window = qobject_cast<QWindow *>(engine.rootObjects().constFirst());
        if (window) {
            window->show();
            window->requestActivate();
        }
        return window;
    }

    /* The page headings, the install console's announcements and the Done
     * page's message share one gap: the install's first step waits out the
     * Install page's heading, the Done page's heading waits out the
     * failure the console announces in the same turn of the event loop,
     * and the Done page's message, its reason and where the log is, follows
     * its heading; nothing else is announced, so none comes close behind
     * another and is dropped. */
    void pageAnnouncedAfterConsole()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        EventStream stream;
        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadRealInstall(engine, strings, dir, stream);
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowActive(window));
        QObject *backend = engine.singletonInstance<QObject *>("org.kdos.installer", "Backend");
        QObject *problem = window->findChild<QObject *>(QStringLiteral("problem"));
        QObject *console = window->findChild<QObject *>(QStringLiteral("console"));
        QVERIFY(backend && problem && console);
        QCOMPARE(backend->property("events").value<QObject *>(), &stream);

        A11yCapture told;
        QVERIFY(QMetaObject::invokeMethod(window, "go", Q_ARG(QVariant, 8)));
        QCOMPARE(problem->property("spokenHeading").toString(), QStringLiteral("Installing KDOS, step 9 of 10"));
        const qreal heading = problem->property("lastSpoken").toReal();
        QVERIFY(heading > 0);
        const QByteArray plan = fixture("success.jsonl");
        QVERIFY(stream.feed(plan.left(plan.indexOf('\n') + 1)));
        QVERIFY(stream.feed(QByteArrayLiteral("{\"t\":\"S\",\"step\":0,\"title\":\"Prepare\"}\n")));
        QTRY_VERIFY_WITH_TIMEOUT(console->property("lastSpoken").toReal() > 0, 3000);
        const qreal step = console->property("lastSpoken").toReal();
        QVERIFY2(step - heading >= 1500, "the first step came within 1500 ms of the page's heading");

        QVERIFY(stream.feed(QByteArrayLiteral("{\"t\":\"F\",\"step\":0,\"text\":\"mkfs.vfat failed (exit 1)\"}\n"
                                              "{\"t\":\"exit\",\"status\":1}\n")));
        QVERIFY(QMetaObject::invokeMethod(backend, "installFinished", Q_ARG(bool, false)));
        QTRY_VERIFY_WITH_TIMEOUT(console->property("lastSpoken").toReal() > step, 3000);
        const qreal failure = console->property("lastSpoken").toReal();
        QVERIFY2(failure - step >= 1500, "the failure came within 1500 ms of the step");
        QCOMPARE(console->property("pending").toList().size(), 0);
        QTRY_COMPARE_WITH_TIMEOUT(problem->property("spokenHeading").toString(), QStringLiteral("The install did not finish, step 10 of 10"), 3000);
        QVERIFY2(problem->property("lastSpoken").toReal() - failure >= 1500, "the Done page's heading came within 1500 ms of the failure");
        const QString message = QStringLiteral("mkfs.vfat failed (exit 1). The full log is /var/log/kinstall.log on this live system.");
        QTRY_COMPARE_WITH_TIMEOUT(problem->property("spokenFollow").toString(), message, 3000);
        QTest::qWait(2000);
        checkSpokenApart(told,
                         {QStringLiteral("Installing KDOS, step 9 of 10"), QStringLiteral("Prepare started"),
                          QStringLiteral("The install failed: mkfs.vfat failed (exit 1)"), QStringLiteral("The install did not finish, step 10 of 10"), message});
    }

    /* A successful install: a step still waiting its turn when the install
     * ends is dropped, since the Done page has been reached by the time it
     * would be spoken; a warning waiting is kept. The Done page's heading
     * and then its message, what to do now, follow on the same clock. */
    void doneAnnouncedAfterSuccess()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        EventStream stream;
        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadRealInstall(engine, strings, dir, stream);
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowActive(window));
        QObject *backend = engine.singletonInstance<QObject *>("org.kdos.installer", "Backend");
        QObject *problem = window->findChild<QObject *>(QStringLiteral("problem"));
        QObject *console = window->findChild<QObject *>(QStringLiteral("console"));
        QVERIFY(backend && problem && console);

        A11yCapture told;
        QVERIFY(QMetaObject::invokeMethod(window, "go", Q_ARG(QVariant, 8)));
        const QByteArray run = fixture("success.jsonl");
        const qsizetype second = run.indexOf('\n', run.indexOf('\n') + 1) + 1;
        QVERIFY(stream.feed(run.left(second)));
        QTRY_VERIFY_WITH_TIMEOUT(console->property("lastSpoken").toReal() > 0, 3000);

        /* The rest at once: the steps after Prepare give way to each other,
         * and the exit line drops the last of them, Finish. */
        QVERIFY(stream.feed(run.mid(second)));
        QCOMPARE(stream.status(), 0);
        const QVariantList waiting = console->property("pending").toList();
        QCOMPARE(waiting.size(), 1);
        QCOMPARE(waiting.constFirst().toMap().value(QStringLiteral("kind")).toString(), QStringLiteral("warn"));
        QTRY_COMPARE_WITH_TIMEOUT(console->property("pending").toList().size(), 0, 3000);

        QVERIFY(QMetaObject::invokeMethod(backend, "installFinished", Q_ARG(bool, true)));
        const QString message = QStringLiteral("Restart into KDOS, and take the install medium out when the screen goes dark. Log in with the account you made.");
        QTRY_COMPARE_WITH_TIMEOUT(problem->property("spokenFollow").toString(), message, 5000);
        QTest::qWait(2000);
        checkSpokenApart(told,
                         {QStringLiteral("Installing KDOS, step 9 of 10"), QStringLiteral("Prepare started"),
                          QStringLiteral("Warning: Limine has no BOOTIA32.EFI — this disk will not start on 32-bit UEFI firmware"),
                          QStringLiteral("KDOS is installed, step 10 of 10"), message});
    }

    /* A failed install retried from the Summary: the stream's reset makes
     * the console's run current again, so the retry's steps are announced
     * like the first run's. */
    void retryAnnouncesSteps()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        EventStream stream;
        QQmlApplicationEngine engine;
        PageStrings strings;
        QWindow *window = loadRealInstall(engine, strings, dir, stream);
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowActive(window));
        QObject *backend = engine.singletonInstance<QObject *>("org.kdos.installer", "Backend");
        QObject *console = window->findChild<QObject *>(QStringLiteral("console"));
        QVERIFY(backend && console);

        const QByteArray plan = fixture("success.jsonl");
        const QByteArray first = plan.left(plan.indexOf('\n') + 1);
        QVERIFY(QMetaObject::invokeMethod(window, "go", Q_ARG(QVariant, 8)));
        QVERIFY(stream.feed(first));
        QVERIFY(stream.feed(QByteArrayLiteral("{\"t\":\"S\",\"step\":0,\"title\":\"Prepare\"}\n")));
        QVERIFY(stream.feed(QByteArrayLiteral("{\"t\":\"F\",\"step\":0,\"text\":\"mkfs.vfat failed (exit 1)\"}\n"
                                              "{\"t\":\"exit\",\"status\":1}\n")));
        QVERIFY(QMetaObject::invokeMethod(backend, "installFinished", Q_ARG(bool, false)));
        QVERIFY(console->property("ended").toBool());
        QTRY_COMPARE_WITH_TIMEOUT(console->property("pending").toList().size(), 0, 5000);

        QVERIFY(QMetaObject::invokeMethod(window, "go", Q_ARG(QVariant, 7)));
        stream.reset();
        QCOMPARE(stream.status(), -1);
        QVERIFY(!console->property("ended").toBool());
        QVERIFY(QMetaObject::invokeMethod(window, "go", Q_ARG(QVariant, 8)));
        A11yCapture told;
        QVERIFY(stream.feed(first));
        QVERIFY(stream.feed(QByteArrayLiteral("{\"t\":\"S\",\"step\":0,\"title\":\"Prepare\"}\n")));
        QTRY_VERIFY_WITH_TIMEOUT(told.texts().contains(QStringLiteral("Prepare started")), 5000);
    }

    /* The prompt before the install: a screen reader hears the sentence
     * naming what is erased with each of its buttons, Cancel, where it
     * opens, and Install, a Tab away. */
    void eraseDialogSaysWhatIsErased()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeWizard(dir);

        QQmlApplicationEngine engine;
        PageStrings strings;
        engine.rootContext()->setContextObject(&strings);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        window->show();
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));
        QObject *backend = engine.singletonInstance<QObject *>("org.kdos.installer", "Backend");
        QObject *erase = window->findChild<QObject *>(QStringLiteral("eraseDialog"));
        QVERIFY(backend && erase);
        backend->property("answers").value<QObject *>()->setProperty("disk", QStringLiteral("/dev/vda"));

        const QString sentence = QStringLiteral("Everything on /dev/vda will be erased. There is no undo after this.");
        QVERIFY(QMetaObject::invokeMethod(erase, "open"));
        QTRY_VERIFY(erase->property("opened").toBool());
        QCOMPARE(erase->property("subtitle").toString(), sentence);
        QObject *focus = window->property("activeFocusItem").value<QObject *>();
        QVERIFY(focus);
        QCOMPARE(focus->property("text").toString(), QStringLiteral("Cancel"));
        QVERIFY(accessible(focus));
        QCOMPARE(accessible(focus)->property("description").toString(), sentence);
        QTest::keyClick(window, Qt::Key_Tab);
        focus = window->property("activeFocusItem").value<QObject *>();
        QVERIFY(focus);
        QCOMPARE(focus->property("text").toString(), QStringLiteral("Install"));
        QVERIFY(accessible(focus));
        QCOMPARE(accessible(focus)->property("description").toString(), sentence);
    }

    /* A reason that holds while the focused field is typed in is announced
     * only once typing pauses: each edit restarts the 800 ms settle. */
    void problemWaitsForTyping()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeWizard(dir);

        QQmlApplicationEngine engine;
        PageStrings strings;
        engine.rootContext()->setContextObject(&strings);
        engine.addImportPath(dir.path());
        engine.load(QUrl::fromLocalFile(dir.filePath(QStringLiteral("main.qml"))));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        window->show();
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));
        QObject *keyboard = window->findChild<QObject *>(QStringLiteral("KeyboardPage"));
        QObject *search = window->findChild<QObject *>(QStringLiteral("search"));
        QObject *problem = window->findChild<QObject *>(QStringLiteral("problem"));
        QVERIFY(keyboard && search && problem);

        const QString mismatch = QStringLiteral("The two passwords do not match.");
        keyboard->setProperty("problem", mismatch);
        keyboard->setProperty("complete", false);
        QVERIFY(QMetaObject::invokeMethod(window, "go", Q_ARG(QVariant, 1)));
        QVERIFY(QMetaObject::invokeMethod(search, "forceActiveFocus"));
        QTRY_VERIFY(search->property("activeFocus").toBool());
        QCOMPARE(problem->property("text").toString(), mismatch);

        QString typed;
        for (int i = 0; i < 8; ++i) {
            typed += QLatin1Char('a' + i);
            search->setProperty("text", typed);
            QTest::qWait(400);
            QCOMPARE(problem->property("spokenText").toString(), QString());
        }
        QElapsedTimer clock;
        clock.start();
        QTRY_COMPARE_WITH_TIMEOUT(problem->property("spokenText").toString(), mismatch, 800 + 1500 + 500);
        QVERIFY(clock.elapsed() >= 350);
    }
};

QTEST_MAIN(InstallerTest)

#include "installertest.moc"
