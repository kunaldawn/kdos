/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   abouttest — what About KDOS says, reads and refuses to read
 */

#include "about.h"

#include <KLocalizedQmlContext>

#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QQmlApplicationEngine>
#include <QQmlExtensionPlugin>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>

Q_IMPORT_QML_PLUGIN(org_kdos_aboutPlugin)

using namespace Qt::StringLiterals;
using namespace Kdos;

/* The documents the stand-in prints are files, not raw strings here: moc loses
 * its place in one and finds no test after it, and a suite with no tests
 * passes. */
static QJsonObject full()
{
    QFile f(QStringLiteral(FIXTURES "/system.json"));
    if (!f.open(QIODevice::ReadOnly)) {
        qFatal("no fixture");
    }
    return QJsonDocument::fromJson(f.readAll()).object();
}

class AboutTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tmp;

    QString write(const QString &name, const QByteArray &bytes)
    {
        const QString path = m_tmp.filePath(name);
        QDir().mkpath(QFileInfo(path).path());
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size()) {
            qFatal("cannot write a fixture");
        }
        return path;
    }

    static QStringList labels(const QJsonObject &o)
    {
        QStringList out;
        const QList<Fact> all = facts(o);
        for (const Fact &f : all) {
            out << f.label;
        }
        return out;
    }

    static QString value(const QJsonObject &o, const QString &label)
    {
        const QList<Fact> all = facts(o);
        for (const Fact &f : all) {
            if (f.label == label) {
                return f.value;
            }
        }
        return {};
    }

    static QStringList texts(QQuickItem *root)
    {
        QStringList out;
        QList<QQuickItem *> todo{root};
        while (!todo.isEmpty()) {
            QQuickItem *i = todo.takeLast();
            if (!i->isVisible()) {
                continue;
            }
            if (const QString t = i->property("text").toString(); !t.isEmpty()) {
                out << t;
            }
            todo << i->childItems();
        }
        return out;
    }

private Q_SLOTS:
    void copiedText()
    {
        QCOMPARE(detailsText(full()),
                 u"KDOS 0.5\n"
                 "Edition: Winter edition\n"
                 "Version: 0.5+abc-dirty\n"
                 "Build: abc-dirty (2027-01-02)\n"
                 "System slot: B, trial\n"
                 "Other slot: A, 0.4\n"
                 "Linux kernel: 7.4.0\n"
                 "C library: musl 1.2.6\n"
                 "KDE Plasma: 6.8.4\n"
                 "Processor: Some CPU\n"
                 "Memory: 16.0 GiB\n"
                 "Session: Plasma 6.8.4 (Wayland)\n"
                 "Accent: bone\n"_s);
        About a;
        a.setCommands({QStringLiteral(FAKE), QStringLiteral(FIXTURES "/system.json")}, {});
        QSignalSpy loaded(&a, &About::systemChanged);
        a.load();
        QVERIFY(loaded.wait());
        QSignalSpy copied(&a, &About::copied);
        a.copyDetails();
        QCOMPARE(copied.size(), 1);
        QCOMPARE(QGuiApplication::clipboard()->text(), detailsText(full()));
        QCOMPARE(a.title(), u"KDOS 0.5"_s);
        QCOMPARE(a.links().size(), 3);
    }

    void unknownHasNoRow()
    {
        QJsonObject o = full();
        for (const auto key : {"edition"_L1, "slot"_L1, "slot_state"_L1, "previous_slot"_L1, "previous_version"_L1, "build_date"_L1, "cpu"_L1, "memory"_L1}) {
            o[key] = QJsonValue::Null;
        }
        QCOMPARE(labels(o), (QStringList{u"Version"_s, u"Build"_s, u"Linux kernel"_s, u"C library"_s, u"KDE Plasma"_s}));
        QCOMPARE(value(o, u"Build"_s), u"abc-dirty"_s);
        QVERIFY(!detailsText(o).contains("Edition"_L1));
        QVERIFY(!detailsText(o).contains("null"_L1));
        QCOMPARE(detailsText({}), u"KDOS\n"_s);
    }

    void slots_()
    {
        QJsonObject o = full();
        QCOMPARE(value(o, u"System slot"_s), u"B, on trial"_s);
        QCOMPARE(value(o, u"Other slot"_s), u"A, 0.4"_s);
        o["previous_version"_L1] = QJsonValue::Null;
        QCOMPARE(value(o, u"Other slot"_s), u"A"_s);
        o["slot_state"_L1] = u"single"_s;
        o["previous_slot"_L1] = QJsonValue::Null;
        QCOMPARE(value(o, u"System slot"_s), u"One root, no second slot"_s);
        QVERIFY(!labels(o).contains(u"Other slot"_s));
        o["live"_L1] = true;
        QCOMPARE(value(o, u"System slot"_s), u"None: this is the live medium"_s);
    }

    void failureIsShown()
    {
        About a;
        a.setCommands({QStringLiteral(FAKE), u"fail"_s, u"no such luck"_s}, {u"/nonexistent/kpkg"_s});
        QSignalSpy loaded(&a, &About::systemChanged);
        a.load();
        QVERIFY(loaded.wait());
        QVERIFY(a.problem().contains("no such luck"_L1));
        QVERIFY(a.factList().isEmpty());
        QCOMPARE(a.title(), u"KDOS"_s);
        a.clearProblem();
        a.loadPackages();
        QTRY_VERIFY(!a.listing());
        QVERIFY(!a.problem().isEmpty());
        /* KDOS's own licence is readable without the list. */
        QCOMPARE(a.packages()->count(), 1);
    }

    void packages()
    {
        About a;
        a.setCommands({}, {QStringLiteral(FAKE), QStringLiteral(FIXTURES "/packages.json")});
        a.loadPackages();
        QVERIFY(a.listing());
        a.loadPackages(); // one run, whatever asks
        QTRY_VERIFY(!a.listing());
        PackageModel *m = a.packages();
        QCOMPARE(m->count(), 4);
        QCOMPARE(m->data(m->index(0), PackageModel::TitleRole).toString(), u"KDOS"_s);
        QCOMPARE(m->data(m->index(0), PackageModel::NameRole).toString(), u"kdos"_s);
        m->setSearch(u" mit "_s);
        QCOMPARE(m->count(), 2);
        m->setSearch(u"mit mus"_s);
        QCOMPARE(m->count(), 1);
        QCOMPARE(m->data(m->index(0), PackageModel::VersionRole).toString(), u"1.2.6"_s);
        m->setSearch(u"gone"_s);
        QVERIFY(m->data(m->index(0), PackageModel::LicenseRole).toString().isEmpty());
        m->setSearch({});
        QCOMPARE(m->count(), 4);
    }

    void licencesStayUnderTheirRoot()
    {
        const QString root = m_tmp.filePath(u"lic"_s);
        write(u"lic/kdos/LICENSE"_s, "MIT License\n");
        write(u"lic/two/LICENSES/GPL.txt"_s, "<b>GPL</b>\n");
        write(u"lic/two/COPYING"_s, "caf\xe9\n");
        write(u"secret/shadow"_s, "root:x\n");
        QVERIFY(QFile::link(u"../kdos/LICENSE"_s, root + u"/two/LICENSE"_s));
        QVERIFY(QFile::link(u"../../secret/shadow"_s, root + u"/two/leak"_s));
        QVERIFY(QFile::link(u"../../secret"_s, root + u"/two/leakdir"_s));
        QVERIFY(QFile::link(u"../secret"_s, root + u"/out"_s));

        /* KDOS's ports link their text to another package's: inside. */
        QCOMPARE(licenceFiles(root, u"two"_s), (QStringList{u"COPYING"_s, u"LICENSE"_s, u"LICENSES/GPL.txt"_s}));
        QCOMPARE(licenceText(root, u"two"_s, u"LICENSE"_s), u"MIT License\n"_s);
        QCOMPARE(licenceText(root, u"two"_s, u"LICENSES/GPL.txt"_s), u"<b>GPL</b>\n"_s);
        QCOMPARE(licenceText(root, u"two"_s, u"COPYING"_s), u"caf\u00e9\n"_s);

        QVERIFY(licenceText(root, u"two"_s, u"leak"_s).isEmpty());
        QVERIFY(licenceText(root, u"two"_s, u"leakdir/shadow"_s).isEmpty());
        QVERIFY(licenceText(root, u"two"_s, u"../../secret/shadow"_s).isEmpty());
        QVERIFY(licenceFiles(root, u"out"_s).isEmpty());
        for (const QString &name : {u".."_s, u"."_s, u""_s, u"../secret"_s, u"/etc"_s, u"none"_s}) {
            QVERIFY2(licenceFiles(root, name).isEmpty(), qPrintable(name));
        }
    }

    void credits()
    {
        const QList<Credit> c = parseCredits("# a\tb\tc\td\n\nS\tN\tP\thttps://n.example/\tport\nshort\tline\n");
        QCOMPARE(c.size(), 1);
        QCOMPARE(c[0].name, u"N"_s);
        QCOMPARE(c[0].url, u"https://n.example/"_s);

        QFile f(QStringLiteral(DATA_DIR "/credits.tsv"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QList<Credit> shipped = parseCredits(f.readAll());
        QVERIFY(shipped.size() > 40);
        QStringList sections;
        for (const Credit &s : shipped) {
            QVERIFY2(s.url.startsWith("http"_L1) && !s.part.isEmpty(), qPrintable(s.name));
            if (sections.isEmpty() || sections.constLast() != s.section) {
                QVERIFY2(!sections.contains(s.section), qPrintable(s.section)); // a section in two places
                sections << s.section;
            }
        }
    }

    void window()
    {
        const QString root = m_tmp.filePath(u"lic"_s);
        write(u"lic/kdos/LICENSE"_s, "MIT License\n");
        write(u"lic/musl/COPYRIGHT"_s, "<img src=\"https://x.example/\">musl as a whole\n");
        QQmlApplicationEngine engine;
        KLocalization::setupLocalizedContext(&engine);
        QStringList warnings;
        connect(&engine, &QQmlEngine::warnings, this, [&warnings](const QList<QQmlError> &list) {
            for (const QQmlError &e : list) {
                /* Kirigami's page row makes a page first and parents it after. */
                if (!e.description().contains("not placed in the graphics scene"_L1)) {
                    warnings << e.toString();
                }
            }
        });
        auto *a = engine.singletonInstance<About *>("org.kdos.about", "About");
        QVERIFY(a);
        a->setCommands({QStringLiteral(FAKE), QStringLiteral(FIXTURES "/system.json")},
                       {QStringLiteral(FAKE), QStringLiteral(FIXTURES "/packages.json")});
        a->setPaths(root, QStringLiteral(DATA_DIR "/credits.tsv"));
        engine.loadFromModule("org.kdos.about", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *w = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        QVERIFY(w);
        a->load();
        QTRY_VERIFY(texts(w->contentItem()).contains(u"KDOS 0.5"_s));
        QVERIFY(texts(w->contentItem()).contains(u"Winter edition"_s));
        QVERIFY(texts(w->contentItem()).contains(u"B, on trial"_s));
        const QString shots = qEnvironmentVariable("KDOS_ABOUT_SHOTS");
        const auto shot = [&](const QString &name) {
            if (!shots.isEmpty()) {
                QTest::qWait(1500);
                w->grabWindow().save(shots + u'/' + name + u".png"_s);
            }
        };
        shot(u"overview"_s);

        Q_EMIT a->pageRequested(u"licences"_s);
        QCOMPARE(w->property("page").toString(), u"licences"_s);
        QTRY_VERIFY(texts(w->contentItem()).contains(u"musl 1.2.6"_s));
        auto *list = w->findChild<QQuickItem *>(u"packageList"_s);
        QVERIFY(list);
        QVERIFY(QMetaObject::invokeMethod(list, "openRow", Q_ARG(int, 0)));
        QTRY_VERIFY(texts(w->contentItem()).contains(u"MIT License\n"_s));
        QVERIFY(QMetaObject::invokeMethod(list, "openRow", Q_ARG(int, 2)));
        /* Markup in a licence is shown, not drawn. */
        QTRY_VERIFY(texts(w->contentItem()).contains(u"<img src=\"https://x.example/\">musl as a whole\n"_s));
        QVERIFY(!texts(w->contentItem()).contains(u"MIT License\n"_s));
        shot(u"licences"_s);

        Q_EMIT a->pageRequested(u"credits"_s);
        QTRY_VERIFY(texts(w->contentItem()).contains(u"Linux"_s) && texts(w->contentItem()).contains(u"The base system"_s));
        shot(u"credits"_s);
        /* The list is worked from the keyboard too: each key opens the row. */
        auto *rows = w->findChild<QQuickItem *>(u"creditList"_s);
        QVERIFY(rows);
        rows->forceActiveFocus(Qt::TabFocusReason);
        QTest::keyClick(w, Qt::Key_Down);
        QTRY_COMPARE(rows->property("currentIndex").toInt(), 0);
        auto *row = rows->property("currentItem").value<QQuickItem *>();
        QVERIFY(row);
        QVERIFY(row->property("highlighted").toBool());
        row->setProperty("url", QString()); // opens nothing here
        QSignalSpy clicked(row, SIGNAL(clicked()));
        for (const Qt::Key key : {Qt::Key_Space, Qt::Key_Return, Qt::Key_Enter}) {
            clicked.clear();
            QTest::keyClick(w, key);
            QVERIFY2(clicked.size() == 1, qPrintable(QString::number(key, 16)));
        }

        /* A problem closed by hand leaves the bar ready for the next one. */
        const QString first = u"no such luck"_s;
        const QString second = u"nor this time"_s;
        const auto shows = [&](const QString &words) {
            const QStringList all = texts(w->contentItem());
            return std::ranges::any_of(all, [&words](const QString &t) {
                return t.contains(words);
            });
        };
        a->setCommands({QStringLiteral(FAKE), u"fail"_s, first}, {});
        a->load();
        QTRY_VERIFY(shows(first));
        auto *bar = w->findChild<QQuickItem *>(u"problemBar"_s);
        QVERIFY(bar);
        QQuickItem *close = nullptr;
        for (QList<QQuickItem *> todo{bar}; !close && !todo.isEmpty();) {
            QQuickItem *i = todo.takeLast();
            if (i->inherits("QQuickAbstractButton") && i->property("text").toString() == "Close"_L1) {
                close = i;
            }
            todo << i->childItems();
        }
        QVERIFY(close);
        QVERIFY(QMetaObject::invokeMethod(close, "click"));
        QTRY_VERIFY(a->problem().isEmpty());
        QTRY_VERIFY(!shows(first));
        a->setCommands({QStringLiteral(FAKE), u"fail"_s, second}, {});
        a->load();
        QTRY_VERIFY(shows(second));
        a->clearProblem();
        QTRY_VERIFY(!bar->isVisible());
        a->setCommands({QStringLiteral(FAKE), QStringLiteral(FIXTURES "/system.json")}, {});
        a->load();

        /* A narrow window holds every page, one column at a time. */
        w->resize(w->minimumSize());
        Q_EMIT a->pageRequested(u"licences"_s);
        QTRY_VERIFY(texts(w->contentItem()).contains(u"musl 1.2.6"_s));
        shot(u"narrow-licences"_s);
        Q_EMIT a->pageRequested(u"overview"_s);
        QTRY_VERIFY(texts(w->contentItem()).contains(u"KDOS 0.5"_s));
        shot(u"narrow-overview"_s);
        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.join(u'\n')));
    }
};

QTEST_MAIN(AboutTest)

#include "abouttest.moc"
