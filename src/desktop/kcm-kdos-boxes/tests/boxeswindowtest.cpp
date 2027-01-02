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
 *
 * The Boxes window over the real kdos-box and an engine that remembers
 * (fake/engine): no box yet, a box made from its first step to its last,
 * its four pages, a create that fails and one that is cancelled.
 *
 * EVERY CONTROL SHOWN HAS AN ACCESSIBLE NAME, and a warning that names a QML
 * file of this application fails the test. With KDOS_TEST_SHOTS naming a
 * directory, each page checked is saved there as a picture.
 */

#include "boxesapp.h"
#include "boxlistmodel.h"

#include <KLocalizedQmlContext>

#include <QAccessible>
#include <QDir>
#include <QFile>
#include <QQmlApplicationEngine>
#include <QQmlExtensionPlugin>
#include <QQmlPropertyMap>
#include <QQuickItem>
#include <QProcess>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QStandardPaths>
#include <QTest>

#include <memory>

Q_IMPORT_QML_PLUGIN(org_kdos_boxesPlugin)

using namespace Qt::StringLiterals;
using Kdos::BoxesApp;
using Kdos::CreateJob;

namespace
{
bool isControl(QAccessible::Role role)
{
    switch (role) {
    case QAccessible::Button:
    case QAccessible::CheckBox:
    case QAccessible::RadioButton:
    case QAccessible::ComboBox:
    case QAccessible::EditableText:
    case QAccessible::SpinBox:
    case QAccessible::Slider:
    case QAccessible::PageTab:
    case QAccessible::ButtonMenu:
    case QAccessible::ButtonDropDown:
    case QAccessible::Link:
    case QAccessible::ListItem:
        return true;
    default:
        return false;
    }
}

/* A read-only text edit is not a control: Kirigami.SelectableLabel and a
 * non-editable ComboBox each carry one inside a parent that holds the name.
 * A SpinBox's own text field is named by the SpinBox around it. */
void unnamed(QQuickItem *item, QStringList *out, int *controls)
{
    if (!item->isVisible()) {
        return;
    }
    if (QAccessibleInterface *iface = QAccessible::queryAccessibleInterface(item)) {
        QAccessibleInterface *up = iface->parent();
        const bool readOnlyText = iface->role() == QAccessible::EditableText && iface->state().readOnly;
        const bool spinField = iface->role() == QAccessible::EditableText && up && up->role() == QAccessible::SpinBox;
        if (isControl(iface->role()) && !readOnlyText && !spinField && !iface->state().invisible) {
            ++*controls;
            if (iface->text(QAccessible::Name).trimmed().isEmpty()) {
                *out << u"%1 %2 (in \"%3\")"_s.arg(QString::number(int(iface->role())),
                                                   QString::fromLatin1(item->metaObject()->className()),
                                                   up ? up->text(QAccessible::Name) : QString());
            }
        }
    }
    const auto children = item->childItems();
    for (QQuickItem *child : children) {
        unnamed(child, out, controls);
    }
}

/* Whether a visible item shows text containing `needle`. */
bool shows(QQuickItem *item, const QString &needle)
{
    if (!item->isVisible()) {
        return false;
    }
    if (item->property("text").toString().contains(needle)) {
        return true;
    }
    const auto children = item->childItems();
    for (QQuickItem *child : children) {
        if (shows(child, needle)) {
            return true;
        }
    }
    return false;
}

/* The first visible accessible object with this name. */
QAccessibleInterface *named(QQuickItem *item, const QString &name)
{
    if (!item->isVisible()) {
        return nullptr;
    }
    if (QAccessibleInterface *iface = QAccessible::queryAccessibleInterface(item)) {
        if (iface->text(QAccessible::Name) == name) {
            return iface;
        }
    }
    const auto children = item->childItems();
    for (QQuickItem *child : children) {
        if (QAccessibleInterface *found = named(child, name)) {
            return found;
        }
    }
    return nullptr;
}


/* A warning about a file of this application, but the one Kirigami's page row
 * causes for every page it makes from a URL. */
QRegularExpression ours()
{
    return QRegularExpression(u"org/kdos/.*\\.qml:\\d+(?!.*was not placed in the graphics scene)"_s, QRegularExpression::DotMatchesEverythingOption);
}
}

class BoxesWindowTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_root;
    std::unique_ptr<QQmlApplicationEngine> m_engine;
    BoxesApp *m_app = nullptr;
    QQuickWindow *m_window = nullptr;
    int m_shot = 0;

    QString at(const QString &rel) const
    {
        return m_root.path() + u'/' + rel;
    }

    void put(const QString &rel, const QString &text, bool program = false) const
    {
        QDir().mkpath(QFileInfo(at(rel)).path());
        QFile f(at(rel));
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(text.toUtf8());
        f.close();
        if (program) {
            f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        }
    }

    QQuickItem *content() const
    {
        return m_window->contentItem();
    }

    /* Presses what a person presses, by the name a screen reader says. */
    void press(const QString &name)
    {
        QTRY_VERIFY2(named(content(), name), qPrintable(u"no "_s + name));
        /* Looked up again after every wait: an interface lives no longer than
         * its item, and waiting lets items go. */
        const auto enabled = [this, &name] {
            QAccessibleInterface *i = named(content(), name);
            return i && !i->state().disabled;
        };
        QTRY_VERIFY2(enabled(), qPrintable(name + u" is disabled"_s));
        QAccessibleInterface *i = named(content(), name);
        QVERIFY(i && i->actionInterface());
        const QStringList can = i->actionInterface()->actionNames();
        i->actionInterface()->doAction(can.contains(QAccessibleActionInterface::pressAction()) ? QAccessibleActionInterface::pressAction()
                                                                                                : QAccessibleActionInterface::toggleAction());
    }

    void everyControlIsNamed(int least)
    {
        QTest::qWait(250);
        if (const QString to = qEnvironmentVariable("KDOS_TEST_SHOTS"); !to.isEmpty()) {
            m_window->grabWindow().save(u"%1/%2-%3.png"_s.arg(to, QString::number(++m_shot), QString::fromLatin1(QTest::currentTestFunction())));
        }
        QStringList missing;
        int controls = 0;
        unnamed(content(), &missing, &controls);
        QVERIFY2(missing.isEmpty(), qPrintable(u"controls without an accessible name: "_s + missing.join(u", "_s)));
        QVERIFY2(controls >= least, qPrintable(u"only %1 controls found"_s.arg(controls)));
    }

    bool says(const QString &text) const
    {
        return shows(content(), text);
    }

private Q_SLOTS:
    void initTestCase()
    {
        QAccessible::setActive(true);
        QVERIFY(m_root.isValid());
        for (const char *d : {"home", "run", "bin", "fake/c", "fake/root/bin"}) {
            QVERIFY(QDir().mkpath(at(QString::fromLatin1(d))));
        }
        QFile::setPermissions(at(u"run"_s), QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        QVERIFY(QFile::link(QStringLiteral(KDOS_APPBOX_PATH), at(u"bin/kdos-box"_s)));
        for (const char *n : {"podman", "distrobox"}) {
            QVERIFY(QFile::link(QStringLiteral(FAKE_DIR "/engine"), at(u"bin/"_s + QString::fromLatin1(n))));
        }
        for (const char *n : {"sh", "cat", "ls", "sed", "test", "env"}) {
            QVERIFY(QFile::link(QStandardPaths::findExecutable(QString::fromLatin1(n)), at(u"fake/root/bin/"_s + QString::fromLatin1(n))));
        }
        put(u"fake/root/bin/sudo"_s, u"#!/bin/sh\nexec \"$@\"\n"_s, true);
        put(u"fake/root/bin/apt-get"_s, u"#!/bin/sh\necho \"Setting up $*\"\nexit 0\n"_s, true);
        put(u"fake/root/bin/dpkg-query"_s, u"#!/bin/sh\nexit 0\n"_s, true);
        put(u"fake/root/usr/share/applications/org.test.Mines.desktop"_s, u"[Desktop Entry]\nType=Application\nName=Mines\nExec=mines\nIcon=nosuchicon\n"_s);
        put(u"fake/images"_s, QString());
        put(u"bases"_s, u"debian\tDebian 13\t267379373\tquay.io/t/debian:13\n"_s);
        qputenv("HOME", at(u"home"_s).toLocal8Bit());
        qputenv("XDG_RUNTIME_DIR", at(u"run"_s).toLocal8Bit());
        qputenv("XDG_DATA_HOME", at(u"home/.local/share"_s).toLocal8Bit());
        qputenv("XDG_CONFIG_HOME", at(u"home/.config"_s).toLocal8Bit());
        qputenv("KDOS_FAKE_DIR", at(u"fake"_s).toLocal8Bit());
        qputenv("KDOS_BASES", at(u"bases"_s).toLocal8Bit());
        qputenv("KDOS_PACKD_SOCKET", at(u"no-packd"_s).toLocal8Bit());
        qputenv("PATH", QByteArray(at(u"bin:"_s).toLocal8Bit() + qgetenv("PATH")));
        QTest::failOnWarning(ours());

        m_engine = std::make_unique<QQmlApplicationEngine>();
        KLocalization::setupLocalizedContext(m_engine.get());
        m_app = m_engine->singletonInstance<BoxesApp *>("org.kdos.boxes", "Boxes");
        QVERIFY(m_app);
        m_app->newBox()->setOnlineProbe([] {
            return true;
        });
        m_engine->loadFromModule("org.kdos.boxes", "Main");
        QCOMPARE(m_engine->rootObjects().size(), 1);
        m_window = qobject_cast<QQuickWindow *>(m_engine->rootObjects().constFirst());
        QVERIFY(m_window);
        m_window->resize(1200, 1000);
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window));
    }

    void init()
    {
        QTest::failOnWarning(ours());
    }

    void cleanupTestCase()
    {
        m_engine.reset();
    }

    /* The window asks for the list itself, because it is visible. */
    void noBoxYet()
    {
        QTRY_VERIFY(says(u"No boxes yet"_s));
        QVERIFY(m_app->isWatching());
        everyControlIsNamed(2);
    }

    void aBoxIsMadeStepByStep()
    {
        press(u"New Box…"_s);
        QTRY_VERIFY(says(u"Step 1 of 4: What It Starts From"_s));
        QTRY_VERIFY(says(u"Debian 13"_s));
        everyControlIsNamed(7);
        press(u"Next"_s);
        QTRY_VERIFY(says(u"Step 2 of 4: Name and Colour"_s));
        QCOMPARE(m_app->newBox()->name(), u"debian"_s);
        everyControlIsNamed(12);
        press(u"Next"_s);
        QTRY_VERIFY(says(u"Step 3 of 4: What It May Reach"_s));
        QTRY_VERIFY(says(u"A box of this kind shares your session"_s));
        press(u"Set Limits"_s);
        everyControlIsNamed(14);
        press(u"Sound"_s);
        QTRY_COMPARE(m_app->newBox()->values()->value(u"audio"_s).toString(), u"no"_s);
        press(u"Next"_s);
        QTRY_VERIFY(says(u"Step 4 of 4: Summary"_s));
        QTRY_VERIFY(says(u"KDOS has not signed it"_s));
        QTRY_VERIFY(says(u"255 MiB"_s));
        everyControlIsNamed(3);
        press(u"Create"_s);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->newBox()->job()->state(), CreateJob::Succeeded, 30000);
        QTRY_VERIFY(says(u"debian Is Ready"_s));
        everyControlIsNamed(5);
        QFile conf(at(u"home/.config/kdos/boxes/debian.conf"_s));
        QVERIFY(conf.open(QIODevice::ReadOnly));
        const QByteArray text = conf.readAll();
        QVERIFY2(text.contains("audio=no"), text.constData());
    }

    void itsApplicationsGoInTheMenu()
    {
        press(u"Add Applications to the Menu…"_s);
        QTRY_COMPARE(m_app->currentBox(), u"debian"_s);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->appsLoad(), BoxesApp::Loaded, 15000);
        QTRY_VERIFY(says(u"Mines"_s));
        everyControlIsNamed(8);
        press(u"Mines in the menu"_s);
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(at(u"home/.local/share/applications/debian.mines.desktop"_s)), 15000);
        QTRY_VERIFY(!m_app->isBusy());
        QTRY_VERIFY(named(content(), u"Mines in the menu"_s)->state().checked);
        press(u"Mines in the menu"_s);
        QTRY_VERIFY_WITH_TIMEOUT(!QFile::exists(at(u"home/.local/share/applications/debian.mines.desktop"_s)), 15000);
        QTRY_VERIFY(!m_app->isBusy());
    }

    void itsOtherPages()
    {
        press(u"Packages"_s);
        QTRY_VERIFY(named(content(), u"Packages to install"_s));
        everyControlIsNamed(8);
        m_app->install(u"gimp"_s);
        QTRY_VERIFY_WITH_TIMEOUT(!m_app->isInstalling(), 15000);
        QVERIFY2(m_app->installLog().contains(u"Setting up"_s), qPrintable(m_app->installLog() + m_app->message()));
        QCOMPARE(m_app->messageType(), int(BoxesApp::Positive));
        press(u"Snapshots"_s);
        QTRY_VERIFY(says(u"Only a box made from a pack has snapshots"_s));
        press(u"Overview"_s);
        QTRY_VERIFY(named(content(), u"Permissions…"_s));
        everyControlIsNamed(10);
        QTRY_VERIFY(!m_app->isBusy());
        press(u"Stop"_s);
        QTRY_VERIFY(named(content(), u"Start"_s));
        QTRY_VERIFY(!m_app->isBusy());
        press(u"Applications"_s);
        QTRY_VERIFY(says(u"Mines"_s));
    }

    void itIsDeleted()
    {
        press(u"Overview"_s);
        press(u"Delete…"_s);
        QTRY_VERIFY(named(content(), u"Also delete its snapshots and the home folder it has of its own"_s));
        everyControlIsNamed(10);
        press(u"Also delete its snapshots and the home folder it has of its own"_s);
        press(u"Delete"_s);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->currentBox(), QString(), 15000);
        QTRY_VERIFY(says(u"debian was deleted."_s));
        QVERIFY(!QFile::exists(at(u"home/.config/kdos/boxes/debian.conf"_s)));
        QTRY_VERIFY(says(u"No boxes yet"_s));
    }

    void offlineAndCancel()
    {
        put(u"fake/images"_s, QString());
        put(u"fake/pull"_s, u"offline"_s);
        press(u"New Box…"_s);
        QTRY_VERIFY(says(u"Step 1 of 4: What It Starts From"_s));
        QTRY_VERIFY(m_app->newBox()->sourceReady());
        press(u"Next"_s);
        press(u"Next"_s);
        press(u"Next"_s);
        QTRY_VERIFY(m_app->newBox()->canCreate());
        m_app->newBox()->setOnlineProbe([] {
            return false;
        });
        QTRY_VERIFY(says(u"This computer is offline"_s));
        QVERIFY(named(content(), u"Create"_s)->state().disabled);
        m_app->newBox()->setOnlineProbe([] {
            return true;
        });
        press(u"Create"_s);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->newBox()->job()->state(), CreateJob::Failed, 20000);
        QCOMPARE(m_app->newBox()->job()->errorCode(), u"offline"_s);
        QTRY_VERIFY(says(u"The download could not be reached"_s));
        QVERIFY(!named(content(), u"Remove the Box"_s));
        everyControlIsNamed(3);

        put(u"fake/pull"_s, u"hang"_s);
        press(u"Try Again"_s);
        QTRY_VERIFY_WITH_TIMEOUT(says(u"Part 1 of the download has begun"_s), 15000);

        /* Closing the window now asks. */
        m_window->close();
        QVERIFY(m_window->isVisible());
        QTRY_VERIFY(named(content(), u"Keep Going in the Background"_s));
        press(u"Stay Here"_s);
        QTRY_VERIFY(!named(content(), u"Keep Going in the Background"_s));
        QVERIFY(m_app->isWorking());

        /* The question goes when what it asks about has ended: its
         * answers would say what is no longer so. */
        m_window->close();
        QTRY_VERIFY(named(content(), u"Keep Going in the Background"_s));
        m_app->newBox()->job()->cancel();
        QTRY_COMPARE_WITH_TIMEOUT(m_app->newBox()->job()->state(), CreateJob::Failed, 30000);
        QTRY_VERIFY(!named(content(), u"Keep Going in the Background"_s));
        QVERIFY(m_window->isVisible());
        QCOMPARE(m_app->newBox()->job()->errorCode(), u"cancelled"_s);
        QVERIFY(!QFile::exists(at(u"home/.config/kdos/boxes/debian.conf"_s)));
        press(u"Close"_s);
        QTRY_VERIFY(says(u"No boxes yet"_s));
        QCOMPARE(m_app->newBox()->job()->state(), CreateJob::Idle);
    }

    /* A box whose setup fails is removed again, and the summary offers to
     * make it once more. */
    void whatWasLeftIsRemoved()
    {
        put(u"fake/pull"_s, QString());
        put(u"fake/setup"_s, u"dies"_s);
        press(u"New Box…"_s);
        QTRY_VERIFY(m_app->newBox()->sourceReady());
        press(u"Next"_s);
        press(u"Next"_s);
        press(u"Next"_s);
        press(u"Create"_s);
        QTRY_COMPARE_WITH_TIMEOUT(m_app->newBox()->job()->state(), CreateJob::Failed, 20000);
        QCOMPARE(m_app->newBox()->job()->errorCode(), u"setup-failed"_s);
        QTRY_VERIFY(m_app->listing()->row(u"debian"_s));
        press(u"Remove the Box"_s);
        QTRY_VERIFY_WITH_TIMEOUT(says(u"Step 4 of 4: Summary"_s), 20000);
        QTRY_VERIFY(m_app->newBox()->canCreate());
        press(u"Cancel"_s);
        QTRY_VERIFY(says(u"No boxes yet"_s));
    }

    /* A shown name and a program's error are any text. Read as markup they
     * could fetch a picture from any address. */
    void aMessageIsNotMarkup()
    {
        put(u"fake/images"_s, u"quay.io/t/debian:13\n"_s);
        put(u"fake/setup"_s, QString());
        QProcess make;
        make.start(u"kdos-box"_s, {u"create"_s, u"odd"_s, u"base=image:quay.io/t/debian:13"_s, u"title=R&D <img src=x>"_s});
        QVERIFY(make.waitForFinished(20000));
        QCOMPARE(make.exitCode(), 0);
        m_app->refresh();
        QTRY_VERIFY(m_app->listing()->row(u"odd"_s));
        Q_EMIT m_app->boxRequested(u"odd"_s);
        QTRY_COMPARE(m_app->currentBox(), u"odd"_s);
        m_app->startBox();
        QTRY_VERIFY(!m_app->isBusy());
        QCOMPARE(m_app->message(), u"R&D <img src=x> is running."_s);
        QTRY_VERIFY(says(u"R&amp;D &lt;img src=x&gt; is running."_s));
        QVERIFY(!says(u"<img src=x> is running."_s));
        m_app->deleteBox(true);
        QTRY_VERIFY(says(u"No boxes yet"_s));
    }

    /* An uninstalled AppImage leaves its settings and its home folder, and no
     * row but this one can delete them. */
    void whatAnAppImageLeftCanGo()
    {
        const QString conf = u"home/.config/kdos/boxes/appimage.demo.conf"_s;
        const QString secret = u"home/.local/share/kdos/boxes/appimage.demo/home/secret"_s;
        put(conf, u"base=image:kdos/appimage.demo\nhome=private\n"_s);
        put(secret, u"x"_s);
        put(u"fake/images"_s, u"quay.io/t/debian:13\n"_s);
        m_app->refresh();
        QTRY_VERIFY(m_app->listing()->row(u"appimage.demo"_s));
        Q_EMIT m_app->boxRequested(u"appimage.demo"_s);
        QTRY_COMPARE(m_app->currentBox(), u"appimage.demo"_s);
        QTRY_VERIFY(says(u"Open its AppImage file again"_s));
        QVERIFY(!says(u"Discover"_s));
        press(u"Delete…"_s);
        press(u"Also delete its snapshots and the home folder it has of its own"_s);
        press(u"Delete"_s);
        QTRY_VERIFY(!m_app->isBusy() && says(u"No boxes yet"_s));
        QVERIFY(!QFile::exists(at(secret)));
        QVERIFY(!QFile::exists(at(conf)));
    }

    /* Installed again while the question is open, an application keeps its
     * files: the tick was for what an uninstalled one left. */
    void whatCameBackStays()
    {
        const QString conf = u"home/.config/kdos/boxes/appimage.demo.conf"_s;
        const QString secret = u"home/.local/share/kdos/boxes/appimage.demo/home/secret"_s;
        put(conf, u"base=image:kdos/appimage.demo\nhome=private\n"_s);
        put(secret, u"x"_s);
        put(u"fake/images"_s, u"quay.io/t/debian:13\n"_s);
        m_app->refresh();
        QTRY_VERIFY(m_app->listing()->row(u"appimage.demo"_s));
        Q_EMIT m_app->boxRequested(u"appimage.demo"_s);
        QTRY_COMPARE(m_app->currentBox(), u"appimage.demo"_s);
        QTRY_VERIFY(says(u"Open its AppImage file again"_s));
        press(u"Delete…"_s);
        press(u"Also delete its snapshots and the home folder it has of its own"_s);
        put(u"fake/images"_s, u"quay.io/t/debian:13\nlocalhost/kdos/appimage.demo:latest\n"_s);
        m_app->refresh();
        QTRY_VERIFY(!m_app->current().value(u"appMissing"_s).toBool());
        press(u"Delete"_s);
        QTRY_VERIFY(!m_app->isBusy());
        QVERIFY(QFile::exists(at(secret)));
        m_app->deleteBox(true);
        QTRY_VERIFY(!m_app->isBusy());
        QVERIFY(QFile::exists(at(secret)));
    }

    void closedItStopsWatching()
    {
        m_window->close();
        QTRY_VERIFY(!m_window->isVisible());
        QTRY_VERIFY(!m_app->isWatching());
    }
};

QTEST_MAIN(BoxesWindowTest)

#include "boxeswindowtest.moc"
