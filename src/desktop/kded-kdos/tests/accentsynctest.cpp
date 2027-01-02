/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kded-kdos — which `kdos theme` a login runs
 *
 * AccentSync against a home, a shipped scheme and a `kdos` that records its
 * arguments and, as the real one does, writes the accent file on a switch.
 * ---------------------------------
 */

#include "accentsync.h"
#include "logic.h"

#include <KConfig>
#include <KConfigGroup>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Kdos;

class AccentSyncTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_root;

    QString at(const char *path) const
    {
        return m_root.filePath(QLatin1String(path));
    }

    static void write(const QString &path, const QByteArray &data)
    {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(data);
    }

    QByteArray read(const char *path) const
    {
        QFile f(at(path));
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }

    QByteArray version() const
    {
        return systemVersion(QStringLiteral("/etc/kdos-release")).toUtf8() + '\n';
    }

    void wear(const QString &scheme)
    {
        KConfig c(at("config/kdeglobals"), KConfig::SimpleConfig);
        c.group(QStringLiteral("General")).writeEntry("ColorScheme", scheme);
        QVERIFY(c.sync());
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_root.isValid());
        write(at("data/color-schemes/KDOSAmber.colors"), "[General]\n");
        write(at("data/color-schemes/KDOSIce.colors"), "[General]\n");
        write(at("bin/kdos"),
              "#!/bin/sh\necho \"$*\" >> \"$KDOS_TEST_ROOT/log\"\n"
              "[ \"$2\" = --refresh ] && exec sleep 0.3\n"
              "for a; do :; done\necho \"$a\" > \"$XDG_CONFIG_HOME/kdos/accent\"\n");
        QVERIFY(QFile::setPermissions(at("bin/kdos"), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("KDOS_TEST_ROOT", m_root.path().toUtf8());
        qputenv("XDG_CONFIG_HOME", at("config").toUtf8());
        qputenv("XDG_STATE_HOME", at("state").toUtf8());
        qputenv("XDG_DATA_HOME", at("home-data").toUtf8());
        qputenv("XDG_DATA_DIRS", QByteArray(at("data").toUtf8() + ":/usr/share"));
        qputenv("PATH", QByteArray(at("bin").toUtf8() + ":" + qgetenv("PATH")));
    }

    void init()
    {
        QFile::remove(at("log"));
        wear(QStringLiteral("KDOSAmber"));
        write(at("config/kdos/accent"), "amber\n");
    }

    /* The accent is in step and the home's files are another version's: an
     * older one's marker, empty or naming it, and a home with none. */
    void refreshesOncePerVersion_data()
    {
        QTest::addColumn<bool>("marked");
        QTest::addColumn<QByteArray>("marker");

        QTest::newRow("empty marker") << true << QByteArray();
        QTest::newRow("older version") << true << QByteArray("0.0\n");
        QTest::newRow("first login") << false << QByteArray();
    }

    void refreshesOncePerVersion()
    {
        QFETCH(bool, marked);
        QFETCH(QByteArray, marker);

        QFile::remove(at("state/kdos/accent-synced"));
        if (marked) {
            write(at("state/kdos/accent-synced"), marker);
        }
        {
            AccentSync sync;
            QSignalSpy done(&sync, &AccentSync::synced);
            QVERIFY(done.wait());
            QCOMPARE(sync.state(), QStringLiteral("idle"));
        }
        QCOMPARE(read("log"), QByteArray("theme --refresh\n"));
        QCOMPARE(read("state/kdos/accent-synced"), version());

        AccentSync next;
        QSignalSpy again(&next, &AccentSync::synced);
        QVERIFY(!again.wait(1000));
        QCOMPARE(read("log"), QByteArray("theme --refresh\n"));
    }

    /* A switch writes every file a refresh does, so it is the only run. */
    void switchIsNoRefresh()
    {
        write(at("state/kdos/accent-synced"), "0.0\n");
        wear(QStringLiteral("KDOSIce"));

        AccentSync sync;
        QSignalSpy done(&sync, &AccentSync::synced);
        QVERIFY(done.wait());
        QCOMPARE(read("log"), QByteArray("theme --from-plasma ice\n"));
        QCOMPARE(read("state/kdos/accent-synced"), version());
    }

    /* Repaint Everything asked for while a refresh runs is not taken for it. */
    void resyncDuringRefresh()
    {
        write(at("state/kdos/accent-synced"), QByteArray());

        AccentSync sync;
        QSignalSpy done(&sync, &AccentSync::synced);
        QTRY_COMPARE(sync.state(), QStringLiteral("running"));
        sync.resync();
        QTRY_COMPARE(done.count(), 2);
        QCOMPARE(read("log"), QByteArray("theme --refresh\ntheme --from-plasma amber\n"));
    }
};

QTEST_GUILESS_MAIN(AccentSyncTest)

#include "accentsynctest.moc"
