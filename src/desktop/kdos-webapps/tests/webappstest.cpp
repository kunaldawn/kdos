/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   webappstest — the window's state over a stand-in for `kdos webapp`
 */

#include "webapps.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace Kdos;

class WebAppsTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tmp;

    QStringList log()
    {
        QFile f(m_tmp.filePath(u"log"_s));
        if (!f.open(QIODevice::ReadOnly)) {
            return {};
        }
        return QString::fromUtf8(f.readAll()).split(u'\n', Qt::SkipEmptyParts);
    }

private Q_SLOTS:
    void init()
    {
        QFile::remove(m_tmp.filePath(u"log"_s));
        qputenv("FAKE_LOG", QFile::encodeName(m_tmp.filePath(u"log"_s)));
    }

    void lists()
    {
        WebApps w;
        w.setCommand({QStringLiteral(FAKE_KDOS)});
        w.refresh();
        QVERIFY(w.busy());
        QTRY_VERIFY(!w.busy());
        QCOMPARE(w.apps().size(), 2);
        QCOMPARE(w.apps()[0].toMap()[u"icon"_s].toString(), u"file:///x/i c.png"_s);
        QCOMPARE(w.apps()[1].toMap()[u"icon"_s].toString(), u"applications-internet"_s);
        /* A site that is a web app already is not suggested again. */
        QCOMPARE(w.sites().size(), 1);
        QCOMPARE(w.sites()[0].toMap()[u"name"_s].toString(), u"Notes"_s);
        w.setSearch(u"pap"_s);
        QCOMPARE(w.sites().size(), 1);
        w.setSearch(u"mail"_s);
        QCOMPARE(w.sites().size(), 0);
    }

    void addPassesWhatWasTyped()
    {
        WebApps w;
        w.setCommand({QStringLiteral(FAKE_KDOS)});
        QSignalSpy added(&w, &WebApps::added);
        w.add(u"  "_s);
        QVERIFY(!w.busy());
        w.refresh();
        w.add(u" https://n.example/?a=$(id) "_s, u" My; \"Notes\" "_s);
        QCOMPARE(w.adding(), u"https://n.example/?a=$(id)"_s);
        w.add(u"https://second.example/"_s); // busy: nothing
        QTRY_VERIFY(!w.busy());
        QCOMPARE(added.size(), 1);
        QCOMPARE(added[0][0].toString(), u"notes"_s);
        QCOMPARE(log(), (QStringList{u"list"_s, u"--json"_s, u"known"_s, u"--json"_s, u"add"_s, u"--name"_s, u"My; \"Notes\""_s, u"https://n.example/?a=$(id)"_s, u"list"_s, u"--json"_s, u"known"_s, u"--json"_s}));
        QVERIFY(w.adding().isEmpty());
    }

    void refusalsAreShown()
    {
        WebApps w;
        w.setCommand({QStringLiteral(FAKE_KDOS)});
        QSignalSpy added(&w, &WebApps::added);
        w.add(u"bad"_s);
        QTRY_VERIFY(!w.busy());
        QCOMPARE(w.problem(), u"that is not an address"_s);
        QVERIFY(added.isEmpty());
        w.remove(u"mail"_s);
        QTRY_VERIFY(!w.busy());
        QCOMPARE(w.problem(), u"Mail is open; close its window and remove it again"_s);
        w.setCommand({u"/nonexistent/kdos"_s});
        w.refresh();
        QTRY_VERIFY(!w.busy());
        QVERIFY(w.loaded());
        QVERIFY(w.apps().isEmpty());
    }
};

QTEST_GUILESS_MAIN(WebAppsTest)

#include "webappstest.moc"
