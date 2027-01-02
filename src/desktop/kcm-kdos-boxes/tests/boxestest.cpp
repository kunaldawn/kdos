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
 * The Boxes module against the REAL kdos-box, built from
 * src/system/kdos-appbox, over a fake container engine (boxfake).
 *
 * The real program is the point: the page writes nothing itself, so what a
 * test asserts on is the profile file kdos-box wrote and the report
 * kdos-box prints, and a change in kdos-box's format fails here first. Only
 * podman and distrobox are fakes, recording every call in calls.log, so the
 * order of a recreate is asserted on what reached the engine.
 *
 * Each test gets its own $HOME, $XDG_RUNTIME_DIR and $XDG_STATE_HOME under
 * a temporary directory, and a $PATH whose first entry is a directory of
 * links: kdos-box to the real binary, podman, distrobox and kdos-appbox to
 * the fake.
 */

#include "accentmodel.h"
#include "boxesmodule.h"
#include "boxlistmodel.h"
#include "boxprofile.h"
#include "boxtool.h"
#include "confinement.h"

#include <KPluginMetaData>

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QValidator>

#include <algorithm>
#include <memory>

using namespace Qt::StringLiterals;

class BoxesTest : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_root;
    std::unique_ptr<Kdos::BoxesModule> m_kcm;
    QByteArray m_path;

    QString root(const QString &rel) const
    {
        return m_root->path() + u'/' + rel;
    }

    void put(const QString &rel, const QString &text) const
    {
        QDir().mkpath(QFileInfo(root(rel)).path());
        QFile f(root(rel));
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(text.toUtf8());
    }

    QString get(const QString &rel) const
    {
        QFile f(root(rel));
        return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
    }

    QString calls() const
    {
        return get(u"fake/calls.log"_s);
    }

    QString profileFile(const QString &box) const
    {
        return get(u"home/.config/kdos/boxes/"_s + box + u".conf"_s);
    }

    /* What the real kdos-box reports for a box, as a person would see it. */
    QString report(const QString &box) const
    {
        QProcess p;
        p.start(u"kdos-box"_s, {u"profile"_s, box});
        p.waitForFinished(10000);
        return QString::fromUtf8(p.readAllStandardOutput());
    }

    void machine()
    {
        m_root = std::make_unique<QTemporaryDir>();
        QVERIFY(m_root->isValid());
        for (const char *d : {"home", "run", "state", "bin", "fake"}) {
            QVERIFY(QDir().mkpath(root(QString::fromLatin1(d))));
        }
        QFile::setPermissions(root(u"run"_s), QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        QVERIFY(QFile::link(QStringLiteral(KDOS_APPBOX_PATH), root(u"bin/kdos-box"_s)));
        for (const char *n : {"podman", "distrobox", "kdos-appbox"}) {
            QVERIFY(QFile::link(QStringLiteral(BOXFAKE_PATH), root(u"bin/"_s + QString::fromLatin1(n))));
        }
        qputenv("HOME", root(u"home"_s).toLocal8Bit());
        qputenv("XDG_RUNTIME_DIR", root(u"run"_s).toLocal8Bit());
        qputenv("XDG_STATE_HOME", root(u"state"_s).toLocal8Bit());
        qputenv("XDG_DATA_HOME", root(u"home/.local/share"_s).toLocal8Bit());
        qputenv("KDOS_FAKE_DIR", root(u"fake"_s).toLocal8Bit());
        qputenv("PATH", QByteArray(root(u"bin"_s).toLocal8Bit() + ':' + m_path));
        qunsetenv("KDOS_FAKE_EXIT");

        /* Three boxes: a running pack box, a stopped image box, and a box
         * that is described and has never been created. */
        put(u"fake/podman.state"_s,
            u"container app.gimp running\n"
            "container dev exited\n"
            "image docker.io/library/debian:trixie\n"_s);
        put(u"home/.config/kdos/boxes/app.gimp.conf"_s, u"base=pack:app.gimp\naccent=amber\n"_s);
        put(u"home/.config/kdos/boxes/dev.conf"_s,
            u"base=image:docker.io/library/debian:trixie\nimage=docker.io/library/debian:trixie\ndisplay=floating\n"_s);
        put(u"home/.config/kdos/boxes/app.later.conf"_s, u"base=pack:app.later\n"_s);
    }

    void module(const QVariantList &args = {})
    {
        m_kcm = std::make_unique<Kdos::BoxesModule>(nullptr, KPluginMetaData(), args);
        m_kcm->load();
        QTRY_VERIFY(m_kcm->boxes()->isLoaded());
    }

    void open(const QString &box)
    {
        QVERIFY(m_kcm->openBox(box));
        QTRY_VERIFY(m_kcm->profile()->notesLoaded());
        QTRY_VERIFY(m_kcm->current().value(u"listed"_s).toBool());
    }

    QVariant row(const QString &box, int role) const
    {
        const int i = m_kcm->boxes()->indexOf(box);
        return i < 0 ? QVariant() : m_kcm->boxes()->data(m_kcm->boxes()->index(i), role);
    }

private Q_SLOTS:
    void initTestCase()
    {
        m_path = qgetenv("PATH");
    }

    void init()
    {
        machine();
    }

    void cleanup()
    {
        m_kcm.reset();
        m_root.reset();
        qputenv("PATH", m_path);
    }

    void listsContainersAndProfiles()
    {
        module();
        QTRY_COMPARE(m_kcm->boxes()->rowCount(), 3);
        QCOMPARE(row(u"app.gimp"_s, Kdos::BoxListModel::StateRole).toString(), u"running"_s);
        QCOMPARE(row(u"app.gimp"_s, Kdos::BoxListModel::AccentRole).toString(), u"amber"_s);
        QCOMPARE(row(u"app.gimp"_s, Kdos::BoxListModel::BaseRole).toString(), u"pack:app.gimp"_s);
        QCOMPARE(row(u"app.gimp"_s, Kdos::BoxListModel::ExportIdRole).toString(), u"app.gimp"_s);
        QVERIFY(row(u"app.gimp"_s, Kdos::BoxListModel::RunningRole).toBool());
        QCOMPARE(row(u"dev"_s, Kdos::BoxListModel::StateTextRole).toString(), u"Stopped"_s);
        QVERIFY(row(u"dev"_s, Kdos::BoxListModel::CreatedRole).toBool());
        QCOMPARE(row(u"dev"_s, Kdos::BoxListModel::ExportIdRole).toString(), QString());
        QCOMPARE(row(u"app.later"_s, Kdos::BoxListModel::StateRole).toString(), u"not created"_s);
        QVERIFY(!row(u"app.later"_s, Kdos::BoxListModel::CreatedRole).toBool());
    }

    /* A title stands in for the name in lists; a container no profile
     * describes says whose it is not. */
    void titlesAndUnmanagedBoxes()
    {
        put(u"fake/podman.state"_s, u"container dev exited\ncontainer alien exited distrobox\n"_s);
        put(u"home/.config/kdos/boxes/dev.conf"_s, u"base=image:docker.io/library/debian:trixie\ntitle=My work\n"_s);
        module();
        QTRY_COMPARE(row(u"dev"_s, Qt::DisplayRole).toString(), u"My work"_s);
        QCOMPARE(row(u"dev"_s, Kdos::BoxListModel::LaneRole).toString(), u"distrobox"_s);
        QVERIFY(!row(u"dev"_s, Kdos::BoxListModel::AppBoxRole).toBool());
        QVERIFY(row(u"app.gimp"_s, Kdos::BoxListModel::AppBoxRole).toBool());
        QCOMPARE(row(u"alien"_s, Kdos::BoxListModel::LaneRole).toString(), u"unmanaged"_s);
        QVERIFY(row(u"alien"_s, Kdos::BoxListModel::SubtitleRole).toString().contains(u"Not managed by KDOS"_s));
        QVERIFY(!row(u"dev"_s, Kdos::BoxListModel::SubtitleRole).toString().contains(u"Not managed"_s));
        const QVariantMap d = m_kcm->boxes()->describe(u"alien"_s);
        QVERIFY(d.value(u"unmanaged"_s).toBool());
        QVERIFY(d.value(u"created"_s).toBool());
        QVERIFY(!m_kcm->boxes()->describe(u"nosuch"_s).value(u"listed"_s).toBool());
    }

    void listingStopsWhileNobodyLooks()
    {
        module();
        QVERIFY(m_kcm->boxes()->isActive());
        m_kcm->boxes()->setActive(false);
        QVERIFY(!m_kcm->boxes()->isActive());
        QTest::qWait(200);
        const qsizetype before = calls().count(u"podman ps"_s);
        m_kcm->boxes()->setActive(true);
        QTRY_VERIFY(calls().count(u"podman ps"_s) > before);
    }

    void confinementIsReadForRunningBoxesOnly()
    {
        put(u"run/kdos/boxes/app.gimp.state"_s,
            u"# kdos-appbox: which boundary held for this box's last launch\n"
            "confinement = unconfined\nlauncher    = app.gimp\nsocket      = refused\n"
            "reason      = kdos-boxsock did not answer within 1 s\ntime        = 1790000000\n"_s);
        put(u"run/kdos/boxes/dev.state"_s, u"confinement = confined\n"_s);
        module();
        QTRY_COMPARE(row(u"app.gimp"_s, Kdos::BoxListModel::ConfinementRole).toString(), u"unconfined"_s);
        QCOMPARE(row(u"app.gimp"_s, Kdos::BoxListModel::ConfinementTextRole).toString(), u"Not confined"_s);
        /* The reason follows the verdict's full stop as a sentence of its
         * own; a program name keeps its spelling. */
        QCOMPARE(row(u"app.gimp"_s, Kdos::BoxListModel::ConfinementReasonRole).toString(), u"kdos-boxsock did not answer within 1 s."_s);
        QCOMPARE(row(u"dev"_s, Kdos::BoxListModel::ConfinementRole).toString(), QString());
        QVERIFY(row(u"app.gimp"_s, Kdos::BoxListModel::SubtitleRole).toString().contains(u"Not confined"_s));

        /* The page's own view of the box carries the reason too. */
        open(u"app.gimp"_s);
        QCOMPARE(m_kcm->current().value(u"confinement"_s).toString(), u"unconfined"_s);
        QCOMPARE(m_kcm->current().value(u"confinementReason"_s).toString(), u"kdos-boxsock did not answer within 1 s."_s);

        /* A reason written as a clause starts with a capital. */
        put(u"run/kdos/boxes/app.gimp.state"_s,
            u"confinement = tagged\nreason      = the box shares the session's runtime directory, so the session's own Wayland socket and bus are in reach\n"_s);
        m_kcm->boxes()->refresh();
        QTRY_COMPARE(row(u"app.gimp"_s, Kdos::BoxListModel::ConfinementRole).toString(), u"tagged"_s);
        QCOMPARE(row(u"app.gimp"_s, Kdos::BoxListModel::ConfinementReasonRole).toString(),
                 u"The box shares the session's runtime directory, so the session's own Wayland socket and bus are in reach."_s);

        /* A reason that opens with a profile key keeps the key's spelling. */
        put(u"run/kdos/boxes/app.gimp.state"_s,
            u"confinement = unconfined\nreason      = wayland = no, and the box shares the session's runtime directory\n"_s);
        m_kcm->boxes()->refresh();
        QTRY_COMPARE(row(u"app.gimp"_s, Kdos::BoxListModel::ConfinementRole).toString(), u"unconfined"_s);
        QCOMPARE(row(u"app.gimp"_s, Kdos::BoxListModel::ConfinementReasonRole).toString(),
                 u"wayland = no, and the box shares the session's runtime directory."_s);

        /* A confined box has nothing to explain, whatever the file says. */
        put(u"run/kdos/boxes/app.gimp.state"_s, u"confinement = confined\nreason = stale\n"_s);
        m_kcm->boxes()->refresh();
        QTRY_COMPARE(row(u"app.gimp"_s, Kdos::BoxListModel::ConfinementRole).toString(), u"confined"_s);
        QCOMPARE(row(u"app.gimp"_s, Kdos::BoxListModel::ConfinementReasonRole).toString(), QString());
    }

    /* A distrobox that is not kdos-box's (kdos-fetch-app's, with no
     * profile, entered with `distrobox enter`) has no record, and shares
     * everything a distrobox shares: it reads as not confined, and says
     * why. kdos-box's own boxes carry the same label and have a profile:
     * with no record they stay unknown. A record still wins over the
     * label. */
    void distroboxWithoutRecordIsNotConfined()
    {
        put(u"fake/podman.state"_s,
            u"container app.gimp running\n"
            "container kdos-debian running distrobox\n"
            "container t4 running distrobox\n"
            "container t5 running distrobox\n"_s);
        put(u"home/.config/kdos/boxes/t4.conf"_s, u"base=image:docker.io/library/debian:trixie\n"_s);
        put(u"home/.config/kdos/boxes/t5.conf"_s, u"base=image:docker.io/library/debian:trixie\nhome=private\nnetwork=none\n"_s);
        put(u"run/kdos/boxes/t4.state"_s, u"confinement = tagged\nreason = the box shares the session's runtime directory\n"_s);
        module();
        QTRY_COMPARE(row(u"kdos-debian"_s, Kdos::BoxListModel::ConfinementRole).toString(), u"unconfined"_s);
        QCOMPARE(row(u"kdos-debian"_s, Kdos::BoxListModel::ConfinementTextRole).toString(), u"Not confined"_s);
        QCOMPARE(row(u"kdos-debian"_s, Kdos::BoxListModel::ConfinementReasonRole).toString(),
                 u"It is a distrobox, which shares your home and the session's runtime directory, display and bus."_s);
        QCOMPARE(row(u"kdos-debian"_s, Qt::DisplayRole).toString(), u"kdos-debian"_s);
        QCOMPARE(row(u"t4"_s, Kdos::BoxListModel::ConfinementRole).toString(), u"tagged"_s);
        QCOMPARE(row(u"t4"_s, Kdos::BoxListModel::ConfinementReasonRole).toString(), u"The box shares the session's runtime directory."_s);
        /* A box with no label and no record still cannot be told, nor can
         * one of kdos-box's that distrobox made and no launch recorded. */
        QCOMPARE(row(u"app.gimp"_s, Kdos::BoxListModel::ConfinementRole).toString(), QString());
        QCOMPARE(row(u"t5"_s, Kdos::BoxListModel::StateRole).toString(), u"running"_s);
        QCOMPARE(row(u"t5"_s, Kdos::BoxListModel::ConfinementRole).toString(), QString());
        QCOMPARE(row(u"t5"_s, Kdos::BoxListModel::ConfinementReasonRole).toString(), QString());

        /* Stopped, it claims nothing. */
        put(u"fake/podman.state"_s, u"container kdos-debian exited distrobox\n"_s);
        m_kcm->boxes()->refresh();
        QTRY_COMPARE(row(u"kdos-debian"_s, Kdos::BoxListModel::StateRole).toString(), u"exited"_s);
        QCOMPARE(row(u"kdos-debian"_s, Kdos::BoxListModel::ConfinementRole).toString(), QString());
        QCOMPARE(row(u"kdos-debian"_s, Kdos::BoxListModel::ConfinementReasonRole).toString(), QString());
    }

    void confinementRecord()
    {
        const Kdos::ConfinementRecord rec = Kdos::parseConfinementRecord(
            u"# kdos-appbox\nconfinement = tagged\nlauncher    = app.maxima.wxmaxima\nruntime     = session\n"
            "bus         = unfiltered\nreason      = the box shares the session's runtime folder\n  and more\n"
            "time        = 1790000000\n"_s);
        QCOMPARE(rec.state, Kdos::Confinement::Tagged);
        QCOMPARE(rec.launcher, u"app.maxima.wxmaxima"_s);
        QCOMPARE(rec.reason, u"the box shares the session's runtime folder"_s);
        QCOMPARE(rec.time.toSecsSinceEpoch(), 1790000000);

        /* The first verdict wins, and a reason is one line of bounded
         * length whatever the file holds. */
        const Kdos::ConfinementRecord two = Kdos::parseConfinementRecord(u"confinement = unconfined\nstate = confined\nreason = "_s + QString(500, u'x'));
        QCOMPARE(two.state, Kdos::Confinement::Unconfined);
        QCOMPARE(two.reason.size(), 300);
        QVERIFY(!Kdos::parseConfinementRecord(u"time = soon\n"_s).time.isValid());
    }

    void parseConfinement_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("id");
        QTest::newRow("key") << u"confinement = confined\n"_s << u"confined"_s;
        QTest::newRow("state key") << u"pid = 4\nstate = tagged\n"_s << u"tagged"_s;
        QTest::newRow("bare word") << u"unconfined\n"_s << u"unconfined"_s;
        QTest::newRow("private alias") << u"confinement = private\n"_s << u"confined"_s;
        QTest::newRow("nothing") << QString() << QString();
        QTest::newRow("unknown word") << u"confinement = maybe\n"_s << QString();
    }

    void parseConfinement()
    {
        QFETCH(QString, text);
        QFETCH(QString, id);
        QCOMPARE(Kdos::confinementId(Kdos::parseConfinement(text)), id);
    }

    void parseListing()
    {
        const auto rows = Kdos::BoxListModel::parseListing(
            u"[{\"name\":\"app.x\",\"base\":\"pack:app.x\",\"state\":\"running\",\"persistence\":\"persistent\",\"accent\":\"ice\",\"disk\":1024,\"created\":1790000000},"
            "{\"name\":\"later\",\"base\":\"\",\"state\":\"not created\",\"persistence\":\"ephemeral\",\"accent\":\"session\",\"disk\":0,\"created\":0},"
            "{\"name\":\"../evil\",\"state\":\"running\"},"
            "{\"name\":\"kdos-debian\",\"base\":\"\",\"state\":\"running\",\"manager\":\"distrobox\"}]"_s);
        QCOMPARE(rows.size(), 3);
        QCOMPARE(rows.at(0).confinement, QString());
        QCOMPARE(rows.at(2).confinement, u"unconfined"_s);
        QVERIFY(rows.at(2).confinementReason.startsWith(u"It is a distrobox"_s));
        QCOMPARE(rows.at(0).accent, u"ice"_s);
        QCOMPARE(rows.at(0).created.toSecsSinceEpoch(), 1790000000);
        QCOMPARE(rows.at(0).diskBytes, 1024);
        QVERIFY(!rows.at(0).diskText().isEmpty());
        QCOMPARE(rows.at(1).state, u"not created"_s);
        QVERIFY(!rows.at(1).hasContainer());
        QVERIFY(!rows.at(1).created.isValid());
        QVERIFY(rows.at(1).diskText().isEmpty());
        /* The table is for a person and reads as no boxes at all. */
        QVERIFY(Kdos::BoxListModel::parseListing(u"BOX  BASE  STATE\napp.a  pack:app.a  running\n"_s).isEmpty());
    }

    void profileIsReadTheWayKdosBoxReadsIt()
    {
        put(u"home/.config/kdos/boxes/dev.conf"_s,
            u"base=image:docker.io/library/debian:trixie\n"
            "network = yes\nhome = 1\ngpu = shared\nrender = pixman\nmemory = 1.5G\ncpus = 2.5\n"
            "autostop = 30m\ngrant = layer-shell window-list,clipboard-history\n"_s);
        module();
        open(u"dev"_s);
        Kdos::BoxProfile *p = m_kcm->profile();
        QCOMPARE(p->values()->value(u"network"_s).toString(), u"private"_s);
        QCOMPARE(p->values()->value(u"home"_s).toString(), u"private"_s);
        QCOMPARE(p->values()->value(u"gpu"_s).toString(), u"yes"_s);
        QCOMPARE(p->values()->value(u"render"_s).toString(), u"software"_s);
        QCOMPARE(p->values()->value(u"memory"_s).toInt(), 1536);
        QCOMPARE(p->values()->value(u"cpus"_s).toInt(), 25);
        QCOMPARE(p->values()->value(u"autostop"_s).toInt(), 1800);
        QCOMPARE(p->values()->value(u"grant"_s).toStringList(), (QStringList{u"layer-shell"_s, u"window-list"_s, u"clipboard-history"_s}));
        QCOMPARE(p->otherGrants(), QStringList{u"clipboard-history"_s});
        QVERIFY(!p->isDirty());
        QVERIFY(!m_kcm->needsSave());
    }

    /* The report's layout, read from a fixed text: every `!` line under the
     * key above it, the two-key note under both, the rest at the top. */
    void reportLinesLandUnderTheirKeys()
    {
        Kdos::BoxProfile p;
        p.applyReport(
            u"box         = dev\n"
            "base        = image:docker.io/library/debian:trixie\n"
            "accent      = ice\n"
            "persistence = ephemeral   recorded in the profile\n"
            "            ! ephemeral is not enforced\n"
            "network     = host        --network host\n"
            "wayland     = no          the box's own tagged socket only\n"
            "            ! wayland=no cannot be enforced on a box created over the session's runtime folder\n"
            "x11         = no          no cookie in its runtime folder\n"
            "gpu         = yes         follows `devices`\n"
            "            ! audio=no gpu=yes cannot be enforced separately\n"
            "home-path   = /home/u/.local/share/kdos/boxes/dev\n"
            "            ! about a key the page does not show\n"
            "            ! boxes/dev.conf: unknown key 'bogus'\n"_s);
        QVERIFY(p.notesLoaded());
        QCOMPARE(p.notes()->value(u"persistence"_s).toStringList(), QStringList{u"ephemeral is not enforced"_s});
        QCOMPARE(p.notes()->value(u"wayland"_s).toStringList().size(), 1);
        QVERIFY(p.notes()->value(u"network"_s).toStringList().isEmpty());
        QVERIFY(p.notes()->value(u"gpu"_s).toStringList().join(u' ').contains(u"audio=no"_s));
        QVERIFY(p.notes()->value(u"audio"_s).toStringList().join(u' ').contains(u"audio=no"_s));
        QCOMPARE(p.generalNotes(), (QStringList{u"about a key the page does not show"_s, u"boxes/dev.conf: unknown key 'bogus'"_s}));
        QCOMPARE(p.mechanisms()->value(u"network"_s).toString(), u"--network host"_s);
        QCOMPARE(p.mechanisms()->value(u"x11"_s).toString(), u"no cookie in its runtime folder"_s);
    }

    /* A limit field's text is final only in its value's own spelling, so a
     * value is not taken under the cursor while it is typed; Return gives
     * what was typed that spelling, and each spelling reads back as the
     * value it spells. */
    void limitTextIsFinalOnlyInItsSpelling()
    {
        Kdos::BoxProfile p;
        int pos = 0;
        QValidator *memory = p.limitValidator(u"memory"_s);
        QVERIFY(memory);
        QCOMPARE(p.limitValidator(u"memory"_s), memory);
        for (QString typed : {u"5"_s, u"512m"_s, u"3 MiB"_s, u"1,5g"_s}) {
            QCOMPARE(memory->validate(typed, pos), QValidator::Intermediate);
        }
        QString typed = u"512m"_s;
        memory->fixup(typed);
        QCOMPARE(typed, p.formatMemory(512));
        QCOMPARE(memory->validate(typed, pos), QValidator::Acceptable);
        QCOMPARE(p.memoryFromText(typed), 512);
        typed = u"3"_s;
        memory->fixup(typed);
        QCOMPARE(p.memoryFromText(typed), 6);

        for (int mib : {0, 6, 512, 1536, 4096}) {
            QCOMPARE(p.memoryFromText(p.formatMemory(mib)), mib);
        }
        for (int tenths : {0, 5, 10, 15, 40}) {
            QCOMPARE(p.cpusFromText(p.formatCpus(tenths)), tenths);
        }
        for (int n : {0, 64, 1024, 65536}) {
            QCOMPARE(p.pidsFromText(p.formatPids(n)), n);
        }
        for (int s : {0, 1, 300, 3600, 5400, 86400, 90061}) {
            QCOMPARE(p.durationFromText(p.formatDuration(s)), s);
        }
        QCOMPARE(p.formatDuration(5400), u"1 hour and 30 minutes"_s);
        QCOMPARE(p.formatDuration(7200), u"2 hours"_s);
        QCOMPARE(p.formatDuration(90061), u"1 day, 1 hour, 1 minute and 1 second"_s);
        QString idle = u"90m"_s;
        p.limitValidator(u"autostop"_s)->fixup(idle);
        QCOMPARE(p.durationFromText(idle), 5400);
        QCOMPARE(p.limitValidator(u"autostop"_s)->validate(idle, pos), QValidator::Acceptable);
    }

    /* A note that names the profile file is about the file, not the key
     * printed above it: the last key of the report is `gpu`, a control. */
    void profileFileNotesAreGeneral()
    {
        Kdos::BoxProfile p;
        const QString bad = u"boxes/dev.conf: 'network=maybe' — network takes host, private or none; the line is ignored"_s;
        p.applyReport(
            u"box         = dev\n"
            "network     = host        --network host\n"
            "gpu         = yes         --volume /dev/dri\n"
            "            ! "_s + bad + u"\n"_s);
        QCOMPARE(p.generalNotes(), QStringList{bad});
        QVERIFY(p.notes()->value(u"gpu"_s).toStringList().isEmpty());
        QVERIFY(p.notes()->value(u"network"_s).toStringList().isEmpty());
    }

    /* The same rule against what the real kdos-box prints, whatever its
     * wording: each `!` line is under the control of the key above it. */
    void eachNoteSitsUnderItsControl()
    {
        put(u"home/.config/kdos/boxes/dev.conf"_s,
            u"base=image:docker.io/library/debian:trixie\nwayland=no\npersistence=ephemeral\naudio=no\nbogus=1\nnetwork=maybe\n"_s);
        module();
        open(u"dev"_s);
        Kdos::BoxProfile *p = m_kcm->profile();

        const QString rep = report(u"dev"_s);
        static const QRegularExpression keyLine(u"^([a-z][a-z0-9-]*)\\s*="_s);
        static const QRegularExpression noteLine(u"^\\s+!\\s*(.*)$"_s);
        QString key;
        int notes = 0;
        for (const QString &line : rep.split(u'\n')) {
            const auto k = keyLine.match(line);
            if (k.hasMatch()) {
                key = k.captured(1);
                continue;
            }
            const auto n = noteLine.match(line);
            if (!n.hasMatch()) {
                continue;
            }
            const QString text = n.captured(1).trimmed();
            ++notes;
            if (Kdos::BoxProfile::editableKeys().contains(key) && !text.startsWith(u"boxes/"_s)) {
                QVERIFY2(p->notes()->value(key).toStringList().contains(text), qPrintable(key + u": "_s + text));
            } else {
                QVERIFY2(p->generalNotes().contains(text), qPrintable(text));
            }
        }
        QVERIFY2(notes > 0, qPrintable(rep));
        QVERIFY2(p->generalNotes().join(u' ').contains(u"unknown key 'bogus'"_s), qPrintable(p->generalNotes().join(u'|')));
        QVERIFY2(p->generalNotes().join(u' ').contains(u"'network=maybe'"_s), qPrintable(p->generalNotes().join(u'|')));
        QVERIFY(!p->mechanisms()->value(u"network"_s).toString().isEmpty());
        QVERIFY(!p->mechanisms()->value(u"ipc"_s).toString().isEmpty());
    }

    /* kdos-box's note on the limits follows its last limit row; the page
     * shows it under the first limit the profile sets. */
    void limitsNoteSitsUnderTheFirstLimitItNames()
    {
        put(u"home/.config/kdos/boxes/dev.conf"_s, u"base=image:docker.io/library/debian:trixie\nmemory=1G\ncpus=2\n"_s);
        module();
        open(u"dev"_s);
        Kdos::BoxProfile *p = m_kcm->profile();
        QTRY_VERIFY(p->notesLoaded());
        const auto limitsNote = [p](const char *key) {
            const QStringList notes = p->notes()->value(QLatin1String(key)).toStringList();
            return std::any_of(notes.cbegin(), notes.cend(), [](const QString &n) {
                return n.startsWith(u"the limits hold"_s);
            });
        };
        QVERIFY2(limitsNote("memory"), qPrintable(report(u"dev"_s)));
        QVERIFY(!limitsNote("cpus"));

        put(u"home/.config/kdos/boxes/dev.conf"_s, u"base=image:docker.io/library/debian:trixie\ncpus=2\npids=100\n"_s);
        open(u"app.gimp"_s);
        open(u"dev"_s);
        QTRY_VERIFY(p->notesLoaded() && limitsNote("cpus"));
        QVERIFY(!limitsNote("pids"));
    }

    /* One check box per grant name, in the order the profile spells them,
     * each with a label and what it lets the box do. */
    void grantsCoverTheVocabulary()
    {
        module();
        QStringList ids;
        for (const QVariant &g : m_kcm->grants()) {
            const QVariantMap m = g.toMap();
            ids << m.value(u"id"_s).toString();
            QVERIFY(!m.value(u"label"_s).toString().isEmpty());
            QVERIFY(!m.value(u"description"_s).toString().isEmpty());
        }
        QCOMPARE(ids, Kdos::BoxProfile::grantVocabulary());
        QCOMPARE(ids.size(), 10);
        QVERIFY(ids.contains(u"input-method"_s));
    }

    void argumentsNameABoxOrNothing()
    {
        QCOMPARE(Kdos::BoxesModule::boxFromArgs({QVariant(u"app.gimp"_s)}), u"app.gimp"_s);
        QCOMPARE(Kdos::BoxesModule::boxFromArgs({QVariant(u"--evil"_s)}), QString());
        QCOMPARE(Kdos::BoxesModule::boxFromArgs({}), QString());

        /* A System Settings already showing the page asks again. */
        module();
        QSignalSpy spy(m_kcm.get(), &Kdos::BoxesModule::boxRequested);
        Q_EMIT m_kcm->activationRequested({QVariant(u"dev"_s)});
        Q_EMIT m_kcm->activationRequested({QVariant(u"../dev"_s)});
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.first().first().toString(), u"dev"_s);
    }

    /* The 6.4 gate: `kdos-box profile` reflects every control. */
    void everyControlReachesKdosBox()
    {
        module();
        open(u"dev"_s);
        QQmlPropertyMap *v = m_kcm->profile()->values();
        v->insert(u"accent"_s, u"ice"_s);
        v->insert(u"grant"_s, QStringList{u"layer-shell"_s, u"window-list"_s});
        v->insert(u"persistence"_s, u"frozen"_s);
        v->insert(u"network"_s, u"none"_s);
        v->insert(u"ipc"_s, u"private"_s);
        v->insert(u"devices"_s, u"private"_s);
        v->insert(u"processes"_s, u"private"_s);
        v->insert(u"home"_s, u"private"_s);
        v->insert(u"init"_s, u"yes"_s);
        v->insert(u"wayland"_s, u"no"_s);
        v->insert(u"audio"_s, u"no"_s);
        v->insert(u"gpu"_s, u"no"_s);
        v->insert(u"render"_s, u"software"_s);
        v->insert(u"memory"_s, 4096);
        v->insert(u"cpus"_s, 15);
        v->insert(u"pids"_s, 512);
        v->insert(u"autostop"_s, 600);
        v->insert(u"x11"_s, u"no"_s);
        /* Every key the page edits is a change. */
        QCOMPARE(m_kcm->profile()->changedKeys(), Kdos::BoxProfile::editableKeys());

        m_kcm->save();
        QTRY_COMPARE(m_kcm->messageType(), int(Kdos::BoxesModule::Positive));

        const QString file = profileFile(u"dev"_s);
        QVERIFY2(file.contains(u"\nx11=no\n"_s), qPrintable(file));
        for (const QString &line : {u"accent=ice"_s,
                                    u"grant=window-list,layer-shell"_s,
                                    u"persistence=frozen"_s,
                                    u"network=none"_s,
                                    u"ipc=private"_s,
                                    u"devices=private"_s,
                                    u"processes=private"_s,
                                    u"home=private"_s,
                                    u"init=yes"_s,
                                    u"wayland=no"_s,
                                    u"audio=no"_s,
                                    u"gpu=no"_s,
                                    u"render=software"_s,
                                    u"memory=4G"_s,
                                    u"cpus=1.5"_s,
                                    u"pids=512"_s,
                                    u"autostop=600s"_s}) {
            QVERIFY2(file.contains(u'\n' + line + u'\n'), qPrintable(line + u" not in:\n"_s + file));
        }
        /* Keys the page does not show keep what they held. */
        QVERIFY(file.contains(u"\ndisplay=floating\n"_s));
        QVERIFY(file.contains(u"\nimage=docker.io/library/debian:trixie\n"_s));

        QString rep = report(u"dev"_s);
        QVERIFY2(rep.contains(u"x11         = no"_s), qPrintable(rep));
        for (const QString &line : {u"network     = none"_s,
                                    u"ipc         = private"_s,
                                    u"processes   = private"_s,
                                    u"home        = private"_s,
                                    u"persistence = frozen"_s,
                                    u"memory      = 4G"_s,
                                    u"cpus        = 1.5"_s,
                                    u"pids        = 512"_s,
                                    u"autostop    = 600"_s,
                                    u"accent      = ice"_s,
                                    u"grant       = window-list,layer-shell"_s,
                                    u"render      = software"_s,
                                    u"gpu         = no"_s}) {
            QVERIFY2(rep.contains(line), qPrintable(line + u" not in:\n"_s + rep));
        }

        /* The page reloads what was written and has nothing left to save. */
        QTRY_VERIFY(!m_kcm->needsSave());
        QCOMPARE(m_kcm->profile()->values()->value(u"memory"_s).toInt(), 4096);
    }

    /* The 6.4 gate: changing network to `none` shows the recreate banner. */
    void createTimeChangeShowsTheRecreateBanner()
    {
        module();
        open(u"dev"_s);
        QVERIFY(!m_kcm->needsRecreate());
        m_kcm->profile()->values()->insert(u"network"_s, u"none"_s);
        m_kcm->save();
        QTRY_VERIFY(m_kcm->needsRecreate());
        QCOMPARE(m_kcm->profile()->pendingRecreate(), QStringList{u"network"_s});

        /* The page's memory outlives the page. */
        m_kcm.reset();
        module();
        open(u"dev"_s);
        QVERIFY(m_kcm->needsRecreate());

        /* A colour is not a create-time key. */
        open(u"app.gimp"_s);
        m_kcm->profile()->values()->insert(u"accent"_s, u"ice"_s);
        m_kcm->save();
        QTRY_COMPARE(m_kcm->messageType(), int(Kdos::BoxesModule::Positive));
        QVERIFY(!m_kcm->needsRecreate());
    }

    void boxWithoutContainerNeedsNoRecreate()
    {
        module();
        open(u"app.later"_s);
        m_kcm->profile()->values()->insert(u"network"_s, u"none"_s);
        m_kcm->save();
        QTRY_COMPARE(m_kcm->messageType(), int(Kdos::BoxesModule::Positive));
        QVERIFY(m_kcm->profile()->pendingRecreate().isEmpty());
        QVERIFY(!m_kcm->needsRecreate());
        QVERIFY(profileFile(u"app.later"_s).contains(u"\nnetwork=none\n"_s));
    }

    void recreateStopsRemovesAndCreates()
    {
        put(u"fake/podman.state"_s, u"container dev running\nimage docker.io/library/debian:trixie\n"_s);
        module();
        open(u"dev"_s);
        m_kcm->profile()->values()->insert(u"network"_s, u"none"_s);
        m_kcm->save();
        QTRY_VERIFY(m_kcm->needsRecreate());

        m_kcm->recreateBox();
        QTRY_VERIFY_WITH_TIMEOUT(!m_kcm->isBusy(), 20000);
        QCOMPARE(m_kcm->messageType(), int(Kdos::BoxesModule::Positive));

        const QString log = calls();
        const qsizetype stop = log.indexOf(u"podman kill --signal TERM dev"_s);
        const qsizetype rm = log.indexOf(u"podman rm dev"_s);
        const qsizetype create = log.indexOf(u"distrobox create --name dev"_s);
        QVERIFY2(stop >= 0 && rm > stop && create > rm, qPrintable(log));
        const QString createLine = log.mid(create, log.indexOf(u'\n', create) - create);
        QVERIFY2(createLine.contains(u"--unshare-netns"_s) && createLine.contains(u"--network none"_s), qPrintable(createLine));
        QVERIFY(get(u"fake/podman.state"_s).contains(u"container dev created"_s));
        QTRY_VERIFY(!m_kcm->needsRecreate());
        QVERIFY(m_kcm->profile()->pendingRecreate().isEmpty());
    }

    /* A create-time change made with `kdos-box profile`, not on the page:
     * the banner comes from the report's `!` line, which the page then does
     * not show as well. */
    void commandLineChangeShowsTheRecreateBanner()
    {
        put(u"fake/podman.state"_s, u"image docker.io/library/debian:trixie\n"_s);
        QProcess p;
        p.start(u"kdos-box"_s, {u"create"_s, u"dev"_s});
        QVERIFY(p.waitForFinished(20000));
        QCOMPARE(p.exitCode(), 0);
        QVERIFY2(get(u"fake/podman.state"_s).contains(u"label dev v1."_s), qPrintable(get(u"fake/podman.state"_s)));
        p.start(u"kdos-box"_s, {u"profile"_s, u"dev"_s, u"network=none"_s});
        QVERIFY(p.waitForFinished(10000));
        QCOMPARE(p.exitCode(), 0);

        module();
        open(u"dev"_s);
        QVERIFY(m_kcm->profile()->pendingRecreate().isEmpty());
        QTRY_VERIFY(m_kcm->needsRecreate());
        QCOMPARE(m_kcm->recreateKeys(), QStringList{u"network"_s});
        QCOMPARE(m_kcm->profile()->staleKeys(), QStringList{u"network"_s});
        const QStringList reported = m_kcm->profile()->generalNotes();
        QVERIFY(std::any_of(reported.cbegin(), reported.cend(), &Kdos::BoxesModule::isRecreateNote));
        const QStringList shown = m_kcm->generalNotes();
        QVERIFY(std::none_of(shown.cbegin(), shown.cend(), &Kdos::BoxesModule::isRecreateNote));

        m_kcm->recreateBox();
        QTRY_VERIFY_WITH_TIMEOUT(!m_kcm->isBusy(), 20000);
        QCOMPARE(m_kcm->messageType(), int(Kdos::BoxesModule::Positive));
        QTRY_VERIFY(!m_kcm->needsRecreate());
        QTRY_VERIFY(m_kcm->recreateKeys().isEmpty());
        const QStringList after = m_kcm->profile()->generalNotes();
        QVERIFY(std::none_of(after.cbegin(), after.cend(), &Kdos::BoxesModule::isRecreateNote));
    }

    /* A create-time setting the page changes and then sets back to what a
     * labelled container was made with leaves no Recreate banner. */
    void settingSetBackNeedsNoRecreate()
    {
        put(u"fake/podman.state"_s, u"image docker.io/library/debian:trixie\n"_s);
        QProcess p;
        p.start(u"kdos-box"_s, {u"create"_s, u"dev"_s});
        QVERIFY(p.waitForFinished(20000));
        QCOMPARE(p.exitCode(), 0);

        module();
        open(u"dev"_s);
        const QVariant network = m_kcm->profile()->values()->value(u"network"_s);
        const QVariant pids = m_kcm->profile()->values()->value(u"pids"_s);
        m_kcm->profile()->values()->insert(u"network"_s, u"none"_s);
        m_kcm->profile()->values()->insert(u"pids"_s, 512);
        m_kcm->save();
        QTRY_COMPARE(m_kcm->recreateKeys(), (QStringList{u"network"_s, u"pids"_s}));
        QCOMPARE(m_kcm->profile()->pendingRecreate(), (QStringList{u"network"_s, u"pids"_s}));

        m_kcm->profile()->values()->insert(u"network"_s, network);
        m_kcm->save();
        QTRY_COMPARE(m_kcm->profile()->pendingRecreate(), QStringList{u"pids"_s});
        QTRY_COMPARE(m_kcm->recreateKeys(), QStringList{u"pids"_s});

        m_kcm->profile()->values()->insert(u"pids"_s, pids);
        m_kcm->save();
        QTRY_VERIFY(m_kcm->profile()->pendingRecreate().isEmpty());
        QTRY_VERIFY(!m_kcm->needsRecreate());
    }

    /* A key the page changed and `kdos-box profile` in a terminal set back:
     * the labelled container's report names no key, so the page forgets
     * the one it remembered and shows no banner when it opens again. */
    void settingSetBackOnTheCommandLineNeedsNoRecreate()
    {
        put(u"fake/podman.state"_s, u"image docker.io/library/debian:trixie\n"_s);
        QProcess p;
        p.start(u"kdos-box"_s, {u"create"_s, u"dev"_s});
        QVERIFY(p.waitForFinished(20000));
        QCOMPARE(p.exitCode(), 0);

        module();
        open(u"dev"_s);
        const QString network = m_kcm->profile()->values()->value(u"network"_s).toString();
        m_kcm->profile()->values()->insert(u"network"_s, u"none"_s);
        m_kcm->save();
        QTRY_COMPARE(m_kcm->profile()->pendingRecreate(), QStringList{u"network"_s});
        QTRY_VERIFY(m_kcm->needsRecreate());
        m_kcm.reset();

        p.start(u"kdos-box"_s, {u"profile"_s, u"dev"_s, u"network="_s + network});
        QVERIFY(p.waitForFinished(10000));
        QCOMPARE(p.exitCode(), 0);
        const QString rep = report(u"dev"_s);
        QVERIFY2(rep.contains(u"\ncreated     = matches "_s), qPrintable(rep));

        module();
        open(u"dev"_s);
        QTRY_VERIFY(m_kcm->profile()->pendingRecreate().isEmpty());
        QVERIFY(!m_kcm->needsRecreate());
        QVERIFY(m_kcm->recreateKeys().isEmpty());
        const QStringList shown = m_kcm->generalNotes();
        QVERIFY2(std::none_of(shown.cbegin(), shown.cend(), [](const QString &n) {
                     return n.contains(u"created"_s);
                 }),
                 qPrintable(shown.join(u'\n')));
    }

    /* A container with no label records nothing to compare with: the
     * report says so, and the page keeps its own memory of the change. */
    void unlabelledContainerKeepsThePagesMemory()
    {
        module();
        open(u"dev"_s);
        const QString network = m_kcm->profile()->values()->value(u"network"_s).toString();
        m_kcm->profile()->values()->insert(u"network"_s, u"none"_s);
        m_kcm->save();
        QTRY_COMPARE(m_kcm->profile()->pendingRecreate(), QStringList{u"network"_s});
        m_kcm.reset();

        QProcess p;
        p.start(u"kdos-box"_s, {u"profile"_s, u"dev"_s, u"network="_s + network});
        QVERIFY(p.waitForFinished(10000));
        QCOMPARE(p.exitCode(), 0);
        const QString rep = report(u"dev"_s);
        QVERIFY2(rep.contains(u"\ncreated     = unrecorded "_s), qPrintable(rep));

        module();
        open(u"dev"_s);
        QCOMPARE(m_kcm->profile()->pendingRecreate(), QStringList{u"network"_s});
        QVERIFY(m_kcm->needsRecreate());
    }

    /* The keys of kdos-box's "set back" sentence, alone or after the
     * sentence naming the keys that still differ. */
    void keysBackFromTheWrite()
    {
        QCOMPARE(Kdos::BoxProfile::keysBackToCreated(u"dev: written — network is what the box was created with, so it is in effect now.\n"_s),
                 QStringList{u"network"_s});
        QCOMPARE(Kdos::BoxProfile::keysBackToCreated(
                     u"dev: written — memory applies at CREATE time, so run `kdos-box remove dev` and create it again for it to take effect. cpus, pids are what the box was created with, so they are in effect now. The rest applies at the box's next launch.\n"_s),
                 (QStringList{u"cpus"_s, u"pids"_s}));
        QVERIFY(Kdos::BoxProfile::keysBackToCreated(u"dev: written — it applies at the box's next launch.\n"_s).isEmpty());
    }

    /* The keys of the `!` line, one or several. */
    void staleKeysFromTheNote()
    {
        Kdos::BoxProfile profile;
        profile.applyReport(u"box         = dev\n"
                            "            ! the profile was written after this box was created: network, memory differ — they apply once `kdos-box remove dev` has run and the box is made again\n"
                            "network     = none       podman --network none\n"_s);
        QCOMPARE(profile.staleKeys(), (QStringList{u"network"_s, u"memory"_s}));
        profile.applyReport(u"box         = dev\nnetwork     = none       podman --network none\n"_s);
        QVERIFY(profile.staleKeys().isEmpty());
    }

    void recreateThatCannotCreateSaysSo()
    {
        /* A pack box is created through kdos-packd, which is not running
         * here: the container goes, the profile stays, and the page says
         * which half happened. */
        module();
        open(u"app.gimp"_s);
        m_kcm->recreateBox();
        QTRY_VERIFY_WITH_TIMEOUT(!m_kcm->isBusy(), 20000);
        QCOMPARE(m_kcm->messageType(), int(Kdos::BoxesModule::Warning));
        QVERIFY2(m_kcm->message().contains(u"creating it again failed"_s), qPrintable(m_kcm->message()));
        QVERIFY(!get(u"fake/podman.state"_s).contains(u"app.gimp"_s));
        QVERIFY(profileFile(u"app.gimp"_s).contains(u"base=pack:app.gimp"_s));
    }

    /* A development box is made again only by Create: no application of
     * it starts it, and `kdos-box start` refuses a box with no container.
     * Create reads the profile remove kept. */
    void removeKeepsTheProfileAndCreateMakesItAgain()
    {
        module();
        open(u"dev"_s);
        QCOMPARE(row(u"dev"_s, Kdos::BoxListModel::StateTextRole).toString(), u"Stopped"_s);
        m_kcm->removeBox();
        QTRY_VERIFY_WITH_TIMEOUT(!m_kcm->isBusy(), 20000);
        QCOMPARE(m_kcm->messageType(), int(Kdos::BoxesModule::Positive));
        QCOMPARE(m_kcm->message(), u"dev was removed. Its settings are kept; Create makes it again from them."_s);
        QVERIFY(!get(u"fake/podman.state"_s).contains(u"container dev"_s));
        QVERIFY(!profileFile(u"dev"_s).isEmpty());
        QTRY_COMPARE(row(u"dev"_s, Kdos::BoxListModel::StateRole).toString(), u"not created"_s);
        QVERIFY(row(u"dev"_s, Kdos::BoxListModel::KeptRole).toBool());
        QCOMPARE(row(u"dev"_s, Kdos::BoxListModel::StateTextRole).toString(), u"Removed — settings kept"_s);
        QTRY_VERIFY(m_kcm->current().value(u"kept"_s).toBool());
        QCOMPARE(m_kcm->current().value(u"stateText"_s).toString(), u"Removed — settings kept"_s);

        m_kcm->createBox();
        QTRY_VERIFY_WITH_TIMEOUT(!m_kcm->isBusy(), 20000);
        QCOMPARE(m_kcm->messageType(), int(Kdos::BoxesModule::Positive));
        QCOMPARE(m_kcm->message(), u"dev was created from its settings."_s);
        QVERIFY2(calls().contains(u"distrobox create --name dev"_s), qPrintable(calls()));
        QVERIFY(get(u"fake/podman.state"_s).contains(u"container dev created"_s));
        QTRY_VERIFY(m_kcm->current().value(u"created"_s).toBool());
        QVERIFY(!row(u"dev"_s, Kdos::BoxListModel::KeptRole).toBool());
        /* The profile create wrote is the kept one, its settings intact. */
        QVERIFY(profileFile(u"dev"_s).contains(u"display=floating"_s));
    }

    /* A store box whose application's uninstall released its image is
     * made again only by installing the application: the listing says the
     * image is absent and the page offers no Create. */
    void storeBoxWithoutItsImageIsNotCreatable()
    {
        put(u"fake/podman.state"_s,
            u"container dev exited\n"
            "image docker.io/library/debian:trixie\n"
            "image kdos/app.there\n"_s);
        put(u"home/.config/kdos/boxes/app.zathura.conf"_s, u"# kept by kdos-box remove; remove --purge deletes it\nbase=image:kdos/app.zathura\n"_s);
        put(u"home/.config/kdos/boxes/app.there.conf"_s, u"base=image:kdos/app.there\n"_s);
        put(u"home/.config/kdos/boxes/myzat.conf"_s, u"base=image:kdos/app.zathura\n"_s);
        module();
        QTRY_VERIFY(m_kcm->boxes()->indexOf(u"app.zathura"_s) >= 0);
        QVERIFY(row(u"app.zathura"_s, Kdos::BoxListModel::KeptRole).toBool());
        open(u"app.zathura"_s);
        QVERIFY(m_kcm->current().value(u"appBox"_s).toBool());
        QVERIFY(m_kcm->current().value(u"appMissing"_s).toBool());
        open(u"app.there"_s);
        QVERIFY(!m_kcm->current().value(u"appMissing"_s).toBool());
        /* Installed, and its box not made: deleting its settings would
         * release the image the application was installed as. */
        QVERIFY(m_kcm->current().value(u"settingsNeeded"_s).toBool());
        m_kcm->removeBox();
        QTRY_VERIFY(!m_kcm->isBusy());
        QVERIFY2(!calls().contains(u"podman rmi"_s), qPrintable(calls()));
        QVERIFY(!profileFile(u"app.there"_s).isEmpty());
        /* A box made on the application's image needs it as much. */
        QTRY_VERIFY(m_kcm->boxes()->indexOf(u"myzat"_s) >= 0);
        open(u"myzat"_s);
        QVERIFY(m_kcm->current().value(u"appMissing"_s).toBool());
        /* A pack box never reads as a missing application. */
        open(u"app.later"_s);
        QVERIFY(!m_kcm->current().value(u"appMissing"_s).toBool());

        /* kdos-box itself refuses, and asks no registry. */
        QProcess p;
        p.start(u"kdos-box"_s, {u"create"_s, u"app.zathura"_s});
        QVERIFY(p.waitForFinished(10000));
        QVERIFY(p.exitCode() != 0);
        QVERIFY2(QString::fromUtf8(p.readAllStandardError()).contains(u"its application is not installed"_s), qPrintable(calls()));
        QVERIFY2(!calls().contains(u"podman pull"_s), qPrintable(calls()));
    }

    /* An application's box is made again by its application's launch. */
    void removingAnAppBoxSaysItsLaunchMakesIt()
    {
        module();
        open(u"app.gimp"_s);
        QVERIFY(m_kcm->current().value(u"appBox"_s).toBool());
        m_kcm->removeBox();
        QTRY_VERIFY_WITH_TIMEOUT(!m_kcm->isBusy(), 20000);
        QCOMPARE(m_kcm->messageType(), int(Kdos::BoxesModule::Positive));
        QCOMPARE(m_kcm->message(), u"app.gimp was removed. Its settings are kept, and it is created again the next time its application starts."_s);
    }

    void neverCreatedIsNotRemoved()
    {
        module();
        QCOMPARE(row(u"app.later"_s, Kdos::BoxListModel::StateTextRole).toString(), u"Not created"_s);
        QVERIFY(!row(u"app.later"_s, Kdos::BoxListModel::KeptRole).toBool());
        /* Create on a box that has a container runs nothing. */
        open(u"dev"_s);
        m_kcm->createBox();
        QCOMPARE(m_kcm->messageType(), int(Kdos::BoxesModule::Information));
        QVERIFY(!calls().contains(u"distrobox create"_s));
    }

    /* The terminal is `kdos-box enter <box> --window`, as KRunner's verb
     * runs it, and only for a box that has a container. */
    void openTerminalEntersTheBox()
    {
        module();
        open(u"dev"_s);
        const QString tool = root(u"bin/kdos-box"_s);
        QVERIFY(QDir().mkpath(root(u"real"_s)));
        QVERIFY(QFile::link(QStringLiteral(KDOS_APPBOX_PATH), root(u"real/kdos-box"_s)));
        QVERIFY(QFile::remove(tool));
        put(u"bin/kdos-box"_s,
            u"#!/bin/sh\n[ \"$1\" = enter ] && { echo \"$*\" > \"%1\"; exit 0; }\nexec \"%2\" \"$@\"\n"_s.arg(root(u"fake/enter.log"_s), root(u"real/kdos-box"_s)));
        QVERIFY(QFile::setPermissions(tool, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
        m_kcm->openTerminal();
        QTRY_COMPARE(get(u"fake/enter.log"_s), u"enter dev --window\n"_s);

        QFile::remove(root(u"fake/enter.log"_s));
        open(u"app.later"_s);
        m_kcm->openTerminal();
        QCOMPARE(m_kcm->messageType(), int(Kdos::BoxesModule::Information));
        QTest::qWait(300);
        QVERIFY(!QFile::exists(root(u"fake/enter.log"_s)));
    }

    /* A development box keeps its own name whatever it exports; only an
     * application's box takes its application's. */
    void rowsAreNamedByWhatTheBoxIs()
    {
        Kdos::BoxRow dev;
        dev.name = u"ubu"_s;
        dev.base = u"image:ubuntu:24.04"_s;
        dev.state = u"running"_s;
        Kdos::BoxListModel::nameRow(dev,
                                    {{u"ubu-galculator"_s, u"Galculator (ubu)"_s, u"galculator"_s, true},
                                     {u"ubu-gedit"_s, u"gedit (ubu)"_s, u"gedit"_s, true}});
        QCOMPARE(dev.displayName, u"ubu"_s);
        QCOMPARE(dev.iconName, u"galculator"_s);
        QCOMPARE(dev.exports, (QStringList{u"Galculator"_s, u"gedit"_s}));
        QVERIFY(!dev.isAppBox());

        Kdos::BoxRow app;
        app.name = u"app.gimp"_s;
        app.base = u"pack:app.gimp"_s;
        Kdos::BoxListModel::nameRow(app, {{u"org.gimp.GIMP"_s, u"GIMP"_s, u"gimp"_s, false}});
        QVERIFY(app.isAppBox());
        QCOMPARE(app.displayName, u"GIMP"_s);
        QCOMPARE(app.iconName, u"gimp"_s);
        QVERIFY(app.exports.isEmpty());

        /* An application's box whose application has gone. */
        Kdos::BoxRow gone;
        gone.name = u"app.mousepad"_s;
        gone.base = u"pack:app.mousepad"_s;
        Kdos::BoxListModel::nameRow(gone, {});
        QCOMPARE(gone.displayName, u"mousepad"_s);
        QCOMPARE(gone.iconName, u"preferences-security"_s);

        /* A store box is an application's box too. */
        Kdos::BoxRow deb;
        deb.name = u"deb.galculator"_s;
        deb.base = u"image:kdos/deb.galculator"_s;
        QVERIFY(deb.isAppBox());
    }

    /* The `!` line kdos-box prints for a profile newer than its container
     * is what the Recreate banner says; the page shows one of the two. */
    void recreateNoteIsKnown()
    {
        QVERIFY(Kdos::BoxesModule::isRecreateNote(
            u"the profile was written after this box was created: network differs — it applies once `kdos-box remove dev` has run and the box is made again"_s));
        QVERIFY(!Kdos::BoxesModule::isRecreateNote(u"boxes/dev.conf: unknown key 'bogus'"_s));
    }

    void removingAnUncreatedBoxDeletesItsSettings()
    {
        module();
        open(u"app.later"_s);
        m_kcm->removeBox();
        QTRY_VERIFY_WITH_TIMEOUT(!m_kcm->isBusy(), 20000);
        QVERIFY(!QFile::exists(root(u"home/.config/kdos/boxes/app.later.conf"_s)));
        QCOMPARE(m_kcm->currentBox(), QString());
        QTRY_COMPARE(m_kcm->boxes()->indexOf(u"app.later"_s), -1);
    }

    /* kdos-box's words reach the page as prose: quoted words and settings
     * as code, a sentence's first word capitalised, nothing else changed. */
    void notesReadAsProse_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<bool>("sentence");
        QTest::addColumn<QString>("markup");
        QTest::newRow("quoted word") << u"the limits hold in the cgroup crun makes the box beside the `session` cgroup"_s << true
                                     << u"<span>The limits hold in the cgroup crun makes the box beside the <code>session</code> cgroup</span>"_s;
        QTest::newRow("setting first") << u"audio=no gpu=yes cannot be enforced."_s << true
                                       << u"<span><code>audio=no</code> <code>gpu=yes</code> cannot be enforced.</span>"_s;
        QTest::newRow("path first") << u"boxes/dev.conf: unknown key 'bogus'"_s << true << u"<span>boxes/dev.conf: unknown key 'bogus'</span>"_s;
        QTest::newRow("escaped") << u"a <b> & c"_s << true << u"<span>A &lt;b&gt; &amp; c</span>"_s;
        QTest::newRow("mechanism") << u"enforced by `kdos-box gc`"_s << false << u"<span>enforced by <code>kdos-box gc</code></span>"_s;
    }

    void notesReadAsProse()
    {
        QFETCH(QString, text);
        QFETCH(bool, sentence);
        QFETCH(QString, markup);
        QCOMPARE(Kdos::BoxProfile::markup(text, sentence), markup);
    }

    /* A command that fails and prints nothing gets a sentence with no
     * colon, and a listing that runs during it never becomes its progress
     * line. */
    void silentFailureHasNoEmptyReason()
    {
        module();
        open(u"dev"_s);
        /* kdos-box itself, except that `start` fails without a word. */
        const QString tool = root(u"bin/kdos-box"_s);
        QVERIFY(QDir().mkpath(root(u"real"_s)));
        QVERIFY(QFile::link(QStringLiteral(KDOS_APPBOX_PATH), root(u"real/kdos-box"_s)));
        QVERIFY(QFile::remove(tool));
        put(u"bin/kdos-box"_s, u"#!/bin/sh\n[ \"$1\" = start ] && { sleep 1; exit 1; }\nexec \"%1\" \"$@\"\n"_s.arg(root(u"real/kdos-box"_s)));
        QVERIFY(QFile::setPermissions(tool, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
        QStringList progress;
        const auto watch = connect(m_kcm.get(), &Kdos::BoxesModule::progressTextChanged, this, [this, &progress] {
            progress << m_kcm->progressText();
        });
        m_kcm->startBox();
        m_kcm->boxes()->refresh();
        QTRY_VERIFY_WITH_TIMEOUT(!m_kcm->isBusy(), 20000);
        QCOMPARE(m_kcm->messageType(), int(Kdos::BoxesModule::Error));
        disconnect(watch);
        QCOMPARE(m_kcm->message(), u"dev did not start."_s);
        for (const QString &line : std::as_const(progress)) {
            QVERIFY2(!line.startsWith(u'[') && !line.startsWith(u'{'), qPrintable(line));
        }
    }

    void startAndStop()
    {
        module();
        open(u"dev"_s);
        m_kcm->startBox();
        QTRY_VERIFY_WITH_TIMEOUT(!m_kcm->isBusy(), 20000);
        QVERIFY(calls().contains(u"podman start dev"_s));
        QTRY_VERIFY(m_kcm->current().value(u"running"_s).toBool());
        m_kcm->stopBox();
        QTRY_VERIFY_WITH_TIMEOUT(!m_kcm->isBusy(), 20000);
        QTRY_VERIFY(!m_kcm->current().value(u"running"_s).toBool());
    }

    void exportNamesTheCatalogueId()
    {
        module();
        open(u"app.gimp"_s);
        m_kcm->exportBox(QUrl::fromLocalFile(root(u"out/gimp"_s)));
        QTRY_VERIFY_WITH_TIMEOUT(!m_kcm->isBusy(), 20000);
        QCOMPARE(m_kcm->messageType(), int(Kdos::BoxesModule::Positive));
        QVERIFY2(calls().contains(u"kdos-appbox export "_s + root(u"out/gimp.ktar"_s) + u" app.gimp\n"_s), qPrintable(calls()));

        /* A box that is not an application box has no archive. */
        open(u"dev"_s);
        m_kcm->exportBox(QUrl::fromLocalFile(root(u"out/dev.ktar"_s)));
        QCOMPARE(m_kcm->messageType(), int(Kdos::BoxesModule::Error));
    }

    void noActWithUnappliedEdits()
    {
        module();
        open(u"dev"_s);
        /* A QML write is what marks the page dirty, and it arrives as
         * valueChanged; insert() from C++ alone is a load. */
        m_kcm->profile()->values()->insert(u"ipc"_s, u"private"_s);
        Q_EMIT m_kcm->profile()->values()->valueChanged(u"ipc"_s, u"private"_s);
        QVERIFY(m_kcm->needsSave());
        m_kcm->startBox();
        QCOMPARE(m_kcm->messageType(), int(Kdos::BoxesModule::Warning));
        QTest::qWait(300);
        QVERIFY(!calls().contains(u"podman start"_s));
    }

    void namesAreCheckedBeforeAnythingRuns()
    {
        module({QVariant(u"../../etc/passwd"_s)});
        QCOMPARE(m_kcm->initialBox(), QString());
        QVERIFY(!m_kcm->openBox(u"-rf"_s));
        QVERIFY(!m_kcm->openBox(u"a b"_s));
        QVERIFY(!m_kcm->openBox(QString()));
        QCOMPARE(m_kcm->messageType(), int(Kdos::BoxesModule::Error));
        m_kcm.reset();
        module({QVariant(u"app.gimp"_s)});
        QCOMPARE(m_kcm->initialBox(), u"app.gimp"_s);
        QVERIFY(Kdos::BoxTool::isValidBoxName(u"app.maxima.wxmaxima"_s));
        QVERIFY(!Kdos::BoxTool::isValidBoxName(QString(64, u'a')));
        QVERIFY(!Kdos::BoxTool::isValidBoxName(u".hidden"_s));
        QVERIFY(!Kdos::BoxTool::isValidBoxName(u"_x"_s));
    }

    /* `processes` defaults to the box's lane, as kdos-box's does: a pack
     * box and a store box have a PID namespace of their own, a development
     * box shares the host's. A profile that does not say is at defaults
     * either way, and Defaults gives each box its lane's value. */
    void processesDefaultFollowsTheLane()
    {
        put(u"home/.config/kdos/boxes/app.there.conf"_s, u"base=image:kdos/app.there\n"_s);
        put(u"home/.config/kdos/boxes/old.conf"_s, u"image=docker.io/library/debian:trixie\n"_s);
        put(u"home/.config/kdos/boxes/late.conf"_s, u"processes=shared\nbase=pack:app.later\n"_s);
        module();
        Kdos::BoxProfile *p = m_kcm->profile();
        const QList<std::pair<QString, QString>> lanes{{u"app.later"_s, u"private"_s},
                                                       {u"app.there"_s, u"private"_s},
                                                       {u"dev"_s, u"shared"_s},
                                                       {u"old"_s, u"shared"_s}};
        for (const auto &[box, want] : lanes) {
            QTRY_VERIFY(m_kcm->boxes()->indexOf(box) >= 0);
            open(box);
            QCOMPARE(p->values()->value(u"processes"_s).toString(), want);
            QVERIFY2(p->isAtDefaults(), qPrintable(box));
            const QString rep = report(box);
            QVERIFY2(rep.contains(u"processes   = "_s + want), qPrintable(rep));
        }

        /* A pack box set to shared, with its base after the key, is off
         * its defaults, and Defaults gives it its own namespace back. */
        QTRY_VERIFY(m_kcm->boxes()->indexOf(u"late"_s) >= 0);
        open(u"late"_s);
        QCOMPARE(p->values()->value(u"processes"_s).toString(), u"shared"_s);
        QVERIFY(!p->isAtDefaults());
        m_kcm->defaults();
        QCOMPARE(p->values()->value(u"processes"_s).toString(), u"private"_s);
        QVERIFY(p->isAtDefaults());
        QVERIFY(p->isDirty());
    }

    void defaultsKeepGrantsThePageDoesNotShow()
    {
        put(u"home/.config/kdos/boxes/dev.conf"_s, u"base=image:docker.io/library/debian:trixie\nnetwork=none\ngrant=window-list,clipboard-history\n"_s);
        module();
        open(u"dev"_s);
        QVERIFY(!m_kcm->profile()->isAtDefaults());
        m_kcm->defaults();
        QCOMPARE(m_kcm->profile()->values()->value(u"network"_s).toString(), u"host"_s);
        QCOMPARE(m_kcm->profile()->values()->value(u"grant"_s).toStringList(), QStringList{u"clipboard-history"_s});
        QVERIFY(m_kcm->profile()->isDirty());
    }

    void conversions_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QString>("raw");
        QTest::addColumn<QVariant>("value");
        QTest::addColumn<QString>("spelled");
        QTest::newRow("memory G") << u"memory"_s << u"4G"_s << QVariant(4096) << u"4G"_s;
        QTest::newRow("memory M") << u"memory"_s << u"1536m"_s << QVariant(1536) << u"1536M"_s;
        QTest::newRow("memory GiB") << u"memory"_s << u"2 GiB"_s << QVariant(2048) << u"2G"_s;
        QTest::newRow("memory bytes") << u"memory"_s << u"1073741824"_s << QVariant(1024) << u"1G"_s;
        QTest::newRow("memory none") << u"memory"_s << QString() << QVariant(0) << QString();
        QTest::newRow("x11 default") << u"x11"_s << QString() << QVariant(u"yes"_s) << u"yes"_s;
        QTest::newRow("x11 yes") << u"x11"_s << u"on"_s << QVariant(u"yes"_s) << u"yes"_s;
        QTest::newRow("x11 off") << u"x11"_s << u"off"_s << QVariant(u"no"_s) << u"no"_s;
        QTest::newRow("x11 never") << u"x11"_s << u"never"_s << QVariant(u"yes"_s) << u"yes"_s;
        QTest::newRow("x11 typo") << u"x11"_s << u"nope"_s << QVariant(u"yes"_s) << u"yes"_s;
        QTest::newRow("grant order") << u"grant"_s << u"secrets layer-shell,odd"_s << QVariant(QStringList{u"secrets"_s, u"layer-shell"_s, u"odd"_s})
                                     << u"layer-shell,secrets,odd"_s;
        QTest::newRow("cpus") << u"cpus"_s << u"2"_s << QVariant(20) << u"2"_s;
        QTest::newRow("cpus fraction") << u"cpus"_s << u"0.5"_s << QVariant(5) << u"0.5"_s;
        QTest::newRow("autostop h") << u"autostop"_s << u"2h"_s << QVariant(7200) << u"7200s"_s;
        QTest::newRow("autostop s") << u"autostop"_s << u"90s"_s << QVariant(90) << u"90s"_s;
        QTest::newRow("autostop off") << u"autostop"_s << u"0s"_s << QVariant(0) << u"0"_s;
        QTest::newRow("network none") << u"network"_s << u"none"_s << QVariant(u"none"_s) << u"none"_s;
        QTest::newRow("network shared") << u"network"_s << u"shared"_s << QVariant(u"host"_s) << u"host"_s;
        QTest::newRow("render off") << u"render"_s << u"off"_s << QVariant(u"software"_s) << u"software"_s;
        QTest::newRow("persistence typo") << u"persistence"_s << u"ephemral"_s << QVariant(u"persistent"_s) << u"persistent"_s;
        QTest::newRow("accent empty") << u"accent"_s << QString() << QVariant(u"session"_s) << u"session"_s;
    }

    void conversions()
    {
        QFETCH(QString, key);
        QFETCH(QString, raw);
        QFETCH(QVariant, value);
        QFETCH(QString, spelled);
        const QVariant v = Kdos::BoxProfile::normalize(key, raw);
        if (value.typeId() == QMetaType::QStringList) {
            QCOMPARE(v.toStringList(), value.toStringList());
        } else {
            QCOMPARE(v.toString(), value.toString());
        }
        QCOMPARE(Kdos::BoxProfile::spell(key, v), spelled);
    }

    void accentsCarryTheirSchemesColours()
    {
        put(u"home/.local/share/color-schemes/KDOSAmber.colors"_s,
            u"[General]\nName=KDOS Amber\n[Colors:Header]\nBackgroundNormal=74,47,0\nForegroundNormal=255,176,0\nDecorationFocus=255,200,0\n"_s);
        put(u"home/.local/share/color-schemes/KDOSIce.colors"_s,
            u"[General]\nName=KDOS Ice\n[WM]\nactiveBackground=18,58,74\nactiveForeground=191,238,255\nactiveBlend=77,215,255\n"_s);
        Kdos::AccentModel model;
        QCOMPARE(model.rowCount(), 9);
        QCOMPARE(model.data(model.index(0), Kdos::AccentModel::IdRole).toString(), u"session"_s);
        const QModelIndex amber = model.index(model.indexOf(u"amber"_s));
        QVERIFY(model.data(amber, Kdos::AccentModel::AvailableRole).toBool());
        QCOMPARE(model.data(amber, Kdos::AccentModel::ColorRole).value<QColor>(), QColor(74, 47, 0));
        QCOMPARE(model.data(amber, Kdos::AccentModel::TextColorRole).value<QColor>(), QColor(255, 176, 0));
        const QModelIndex ice = model.index(model.indexOf(u"ice"_s));
        QCOMPARE(model.data(ice, Kdos::AccentModel::ColorRole).value<QColor>(), QColor(18, 58, 74));
        QCOMPARE(model.data(amber, Kdos::AccentModel::AccentColorRole).value<QColor>(), QColor(255, 200, 0));
        QCOMPARE(model.data(ice, Kdos::AccentModel::AccentColorRole).value<QColor>(), QColor(77, 215, 255));
        const QModelIndex paper = model.index(model.indexOf(u"paper"_s));
        QVERIFY(!model.data(paper, Kdos::AccentModel::AvailableRole).toBool());
        QCOMPARE(Kdos::AccentModel::schemeName(u"session"_s), u"KDOSBox"_s);
        QCOMPARE(Kdos::AccentModel::schemeName(u"borland"_s), u"KDOSBorland"_s);
    }
};

QTEST_GUILESS_MAIN(BoxesTest)

#include "boxestest.moc"
