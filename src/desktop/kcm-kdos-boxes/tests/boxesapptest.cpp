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
 * The Boxes application's state over a kdos-box that answers from files
 * (fake/kdos-box): the job that makes a box through every stage and every
 * error code, the draft's words, and each act on a box with its failure.
 */

#include "boxesapp.h"
#include "boxlistmodel.h"
#include "boxprofile.h"

#include <QDir>
#include <QFile>
#include <QQmlPropertyMap>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;
using Kdos::BoxesApp;
using Kdos::CreateJob;
using Kdos::NewBox;

class BoxesAppTest : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_root;
    std::unique_ptr<BoxesApp> m_app;
    QByteArray m_path;

    QString at(const QString &rel) const
    {
        return m_root->path() + u'/' + rel;
    }

    void put(const QString &rel, const QString &text) const
    {
        QDir().mkpath(QFileInfo(at(rel)).path());
        QFile f(at(rel));
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(text.toUtf8());
    }

    void answer(const QString &verb, const QString &out, int code = 0, const QString &err = QString()) const
    {
        put(u"fake/answer/"_s + verb + u".out"_s, out);
        put(u"fake/answer/"_s + verb + u".err"_s, err);
        put(u"fake/answer/"_s + verb + u".exit"_s, QString::number(code));
    }

    QStringList calls(const QString &verb) const
    {
        QFile f(at(u"fake/calls.log"_s));
        if (!f.open(QIODevice::ReadOnly)) {
            return {};
        }
        return QString::fromUtf8(f.readAll()).split(u'\n', Qt::SkipEmptyParts).filter(u"kdos-box "_s + verb);
    }

    NewBox *draft() const
    {
        return m_app->newBox();
    }

    void open(const QString &box)
    {
        m_app->refresh();
        QTRY_VERIFY(m_app->isLoaded());
        QVERIFY(m_app->openBox(box));
        QTRY_VERIFY(m_app->current().value(u"listed"_s).toBool());
    }

private Q_SLOTS:
    void initTestCase()
    {
        m_path = qgetenv("PATH");
    }

    void init()
    {
        m_root = std::make_unique<QTemporaryDir>();
        QVERIFY(m_root->isValid());
        for (const char *d : {"home", "run", "bin", "fake/answer"}) {
            QVERIFY(QDir().mkpath(at(QString::fromLatin1(d))));
        }
        QVERIFY(QFile::link(QStringLiteral(FAKE_DIR "/kdos-box"), at(u"bin/kdos-box"_s)));
        qputenv("HOME", at(u"home"_s).toLocal8Bit());
        qputenv("XDG_RUNTIME_DIR", at(u"run"_s).toLocal8Bit());
        qputenv("XDG_DATA_HOME", at(u"home/.local/share"_s).toLocal8Bit());
        qputenv("XDG_CONFIG_HOME", at(u"home/.config"_s).toLocal8Bit());
        qputenv("KDOS_FAKE_DIR", at(u"fake"_s).toLocal8Bit());
        qputenv("PATH", QByteArray(at(u"bin"_s).toLocal8Bit() + ':' + m_path));
        answer(u"list"_s,
               u"[{\"name\":\"app.kate\",\"base\":\"image:kdos/app.kate\",\"state\":\"exited\",\"lane\":\"store\",\"title\":\"\"},"
               "{\"name\":\"alien\",\"base\":\"\",\"state\":\"exited\",\"lane\":\"unmanaged\",\"manager\":\"distrobox\",\"title\":\"\"},"
               "{\"name\":\"app.gimp\",\"base\":\"pack:app.gimp\",\"state\":\"exited\",\"lane\":\"pack\",\"title\":\"\",\"snapshots\":2},"
               "{\"name\":\"dev\",\"base\":\"image:quay.io/t/debian:13\",\"state\":\"running\",\"lane\":\"distrobox\",\"title\":\"Work\"},"
               "{\"name\":\"own\",\"base\":\"pack:base.x\",\"state\":\"running\",\"lane\":\"pack\",\"title\":\"\"}]\n"_s);
        answer(u"bases"_s,
               u"{\"distributions\":[{\"id\":\"debian\",\"title\":\"Debian 13\",\"base\":\"image:quay.io/t/debian:13\",\"bytes\":267379373,\"present\":false},"
               "{\"id\":\"arch\",\"title\":\"Arch Linux\",\"base\":\"image:quay.io/t/arch:1\",\"bytes\":5,\"present\":true}],"
               "\"packs\":[],\"images\":[],"
               "\"boxes\":[{\"name\":\"dev\",\"title\":\"Work\",\"base\":\"image:quay.io/t/debian:13\",\"lane\":\"distrobox\",\"clone\":\"software\"},"
               "{\"name\":\"own\",\"title\":\"\",\"base\":\"pack:base.x\",\"lane\":\"pack\",\"clone\":\"full\"}]}\n"_s);
        m_app = std::make_unique<BoxesApp>();
        draft()->setOnlineProbe([] {
            return true;
        });
    }

    void cleanup()
    {
        m_app.reset();
        m_root.reset();
        qputenv("PATH", m_path);
    }

    /* ── the job ─────────────────────────────────────────────────────── */

    /* Lines as kdos-box writes them for a distribution that is fetched. */
    void progressLinesMakeStages()
    {
        CreateJob job;
        put(u"fake/answer/create.hang"_s, QString());
        job.start(u"dev2"_s, {u"create"_s, u"dev2"_s}, {u"create"_s, u"setup"_s});
        QCOMPARE(job.state(), CreateJob::Running);
        const auto states = [&job] {
            QStringList s;
            for (const QVariant &v : job.stages()) {
                s << v.toMap().value(u"state"_s).toString();
            }
            return s.join(u' ');
        };
        QCOMPARE(states(), u"waiting waiting"_s);
        /* The program itself has to be there before the job goes: a TERM
         * before its exec is the test's own process's to handle. */
        QTRY_COMPARE(calls(u"create"_s).size(), 1);
        /* A stage nobody announced takes its place in the order. */
        job.takeLine("{\"stage\":\"pull\"}");
        QCOMPARE(states(), u"current waiting waiting"_s);
        QCOMPARE(job.headline(), u"Downloading the software…"_s);
        QCOMPARE(job.detail(), QString());
        job.takeLine("{\"stage\":\"pull\",\"layer\":2}");
        QCOMPARE(job.detail(), u"Part 2 of the download has begun"_s);
        job.takeLine("{\"stage\":\"create\"}");
        QCOMPARE(states(), u"done current waiting"_s);
        job.takeLine("{\"stage\":\"created\",\"box\":\"dev2\",\"lane\":\"distrobox\"}");
        job.takeLine("{\"stage\":\"setup\"}");
        QCOMPARE(states(), u"done done current"_s);
        job.takeLine("{\"stage\":\"setup\",\"step\":\"Installing basic packages\"}");
        QCOMPARE(job.detail(), u"Installing basic packages"_s);
        /* What is not known is passed over. */
        job.takeLine("{\"stage\":\"polish\",\"n\":1}");
        job.takeLine("not json");
        QCOMPARE(states(), u"done done current"_s);
        QCOMPARE(job.detail(), u"Installing basic packages"_s);
    }

    void aWholeRunSucceeds()
    {
        answer(u"create"_s,
               u"{\"stage\":\"pull\"}\n{\"stage\":\"pull\",\"layer\":1}\n{\"stage\":\"create\"}\n"
               "{\"stage\":\"created\",\"box\":\"d\",\"lane\":\"distrobox\"}\n{\"stage\":\"setup\"}\n{\"stage\":\"ready\",\"box\":\"d\",\"lane\":\"distrobox\"}\n"_s,
               0,
               u"Copying blob sha256:aa\n"_s);
        CreateJob job;
        QSignalSpy ended(&job, &CreateJob::finished);
        job.start(u"d"_s, {u"create"_s, u"d"_s}, {u"pull"_s, u"create"_s, u"setup"_s});
        QTRY_COMPARE(ended.count(), 1);
        QCOMPARE(job.state(), CreateJob::Succeeded);
        QVERIFY(!job.leftBox());
        QCOMPARE(job.log(), u"Copying blob sha256:aa"_s);
        for (const QVariant &v : job.stages()) {
            QCOMPARE(v.toMap().value(u"state"_s).toString(), u"done"_s);
        }
    }

    /* Exit 0 without `ready` is not a box that can be used. */
    void anEndWithoutReadyIsAFailure()
    {
        answer(u"create"_s, u"{\"stage\":\"create\"}\n{\"stage\":\"created\",\"box\":\"d\",\"lane\":\"distrobox\"}\n"_s);
        CreateJob job;
        job.start(u"d"_s, {u"create"_s, u"d"_s}, {u"create"_s});
        QTRY_COMPARE(job.state(), CreateJob::Failed);
        QCOMPARE(job.errorCode(), u"failed"_s);
        QVERIFY(job.leftBox());
    }

    void everyCodeHasOneSentenceAndOneAction_data()
    {
        QTest::addColumn<bool>("kept");
        QTest::addColumn<QString>("action");
        QTest::addColumn<QString>("title");
        QTest::newRow("name") << false << u"name"_s << u"That name cannot be used"_s;
        QTest::newRow("value") << false << u"reach"_s << u"A setting was refused"_s;
        QTest::newRow("base") << false << u"source"_s << u"A box cannot be made from that"_s;
        QTest::newRow("exists") << true << u"name"_s << u"That name is taken"_s;
        QTest::newRow("not-found") << false << u"source"_s << u"The software was not found"_s;
        QTest::newRow("store-image") << false << u"store"_s << u"The application is not installed"_s;
        QTest::newRow("no-space") << false << u"retry"_s << u"There is not enough space"_s;
        QTest::newRow("offline") << false << u"retry"_s << u"The download could not be reached"_s;
        QTest::newRow("packd") << false << u"retry"_s << u"The pack service did not answer"_s;
        QTest::newRow("live-session") << false << u""_s << u"This box needs an installed system"_s;
        QTest::newRow("setup-timeout") << true << u"resume"_s << u"Setting the box up took too long"_s;
        QTest::newRow("setup-failed") << true << u"resume"_s << u"The box could not be set up"_s;
        QTest::newRow("cancelled") << false << u"retry"_s << u"Cancelled"_s;
        QTest::newRow("failed") << false << u"retry"_s << u"The box was not made"_s;
        /* One a later kdos-box adds. */
        QTest::newRow("moon-phase") << false << u"retry"_s << u"The box was not made"_s;
    }

    void everyCodeHasOneSentenceAndOneAction()
    {
        QFETCH(bool, kept);
        QFETCH(QString, action);
        QFETCH(QString, title);
        const QString code = QString::fromLatin1(QTest::currentDataTag());
        answer(u"create"_s, u"{\"stage\":\"create\"}\n{\"error\":\"%1\",\"text\":\"the command's words\",\"kept\":%2}\n"_s.arg(code, kept ? u"true"_s : u"false"_s), 1);
        CreateJob job;
        job.start(u"d"_s, {u"create"_s, u"d"_s}, {u"create"_s, u"setup"_s});
        QTRY_COMPARE(job.state(), CreateJob::Failed);
        QCOMPARE(job.errorCode(), code);
        QCOMPARE(job.errorAction(), action);
        QCOMPARE(job.errorTitle(), title);
        QVERIFY(!job.errorText().isEmpty());
        QVERIFY(!job.errorActionText().isEmpty());
        QCOMPARE(job.errorDetail(), u"the command's words"_s);
        /* The box of somebody else is never offered for removal. */
        QCOMPARE(job.leftBox(), kept && code != "exists"_L1);
    }

    void everyDocumentedCodeIsTested()
    {
        for (const QString &code : CreateJob::knownCodes()) {
            if (code != "failed"_L1) {
                QVERIFY2(CreateJob::problemFor(code, u"d"_s, false).title != CreateJob::problemFor(u"failed"_s, u"d"_s, false).title, qPrintable(code));
            }
        }
    }

    /* kdos-box refuses a file before its first line of JSON. */
    void anImportRefusedInWordsIsExplained()
    {
        answer(u"import"_s, QString(), 1, u"kdos-box: kdos-packd is not running\n"_s);
        CreateJob job;
        job.start(u"d"_s, {u"import"_s, u"/x.kpack"_s}, {u"create"_s});
        QTRY_COMPARE(job.state(), CreateJob::Failed);
        QCOMPARE(job.errorCode(), u"packd"_s);
        answer(u"import"_s, QString(), 1, u"kdos-box: x.kpack: not signed by a key this system trusts\n"_s);
        job.start(u"d"_s, {u"import"_s, u"/x.kpack"_s}, {u"create"_s});
        QTRY_COMPARE(job.state(), CreateJob::Failed);
        QCOMPARE(job.errorCode(), u"failed"_s);
        QCOMPARE(job.errorDetail(), u"kdos-box: x.kpack: not signed by a key this system trusts"_s);
    }

    void cancelIsATermAndAWait()
    {
        answer(u"create"_s, u"{\"stage\":\"pull\"}\n"_s);
        put(u"fake/answer/create.hang"_s, QString());
        CreateJob job;
        job.start(u"d"_s, {u"create"_s, u"d"_s}, {u"pull"_s, u"create"_s});
        QTRY_COMPARE(job.headline(), u"Downloading the software…"_s);
        job.cancel();
        QCOMPARE(job.state(), CreateJob::Cancelling);
        QVERIFY(job.isActive());
        QTRY_COMPARE(job.state(), CreateJob::Failed);
        QCOMPARE(job.errorCode(), u"cancelled"_s);
        QVERIFY(!job.leftBox());
        QFile log(at(u"fake/calls.log"_s));
        QVERIFY(log.open(QIODevice::ReadOnly));
        QVERIFY(log.readAll().contains("ended by TERM"));
    }

    /* Setup that failed goes on with the box that is there. */
    void resumeStartsTheSameBox()
    {
        answer(u"create"_s, u"{\"stage\":\"created\",\"box\":\"d\",\"lane\":\"distrobox\"}\n{\"stage\":\"setup\"}\n{\"error\":\"setup-failed\",\"text\":\"x\",\"kept\":true}\n"_s, 70);
        answer(u"start"_s, u"{\"stage\":\"setup\"}\n{\"stage\":\"ready\",\"box\":\"d\",\"lane\":\"distrobox\"}\n"_s);
        CreateJob job;
        job.start(u"d"_s, {u"create"_s, u"d"_s}, {u"create"_s, u"setup"_s});
        QTRY_COMPARE(job.state(), CreateJob::Failed);
        QVERIFY(job.leftBox());
        job.resume();
        QTRY_COMPARE(job.state(), CreateJob::Succeeded);
        QCOMPARE(calls(u"start"_s), QStringList{u"kdos-box start d --wait --progress=json"_s});
    }

    /* ── the draft ───────────────────────────────────────────────────── */

private:
    void begin()
    {
        m_app->refresh();
        QTRY_VERIFY(m_app->isLoaded());
        draft()->begin();
        QTRY_VERIFY(draft()->isLoaded());
    }

private Q_SLOTS:
    void onlyWhatDiffersIsSent()
    {
        begin();
        QCOMPARE(draft()->name(), u"debian"_s);
        QCOMPARE(draft()->words(), (QStringList{u"create"_s, u"debian"_s, u"base=image:quay.io/t/debian:13"_s}));
        QVERIFY(draft()->isDevelopment());
        draft()->values()->insert(u"network"_s, u"none"_s);
        draft()->setTitle(u"  My box "_s);
        QCOMPARE(draft()->words(), (QStringList{u"create"_s, u"debian"_s, u"base=image:quay.io/t/debian:13"_s, u"title=My box"_s, u"network=none"_s}));
        draft()->setSource(NewBox::Software);
        draft()->setFromBox(u"own"_s);
        QCOMPARE(draft()->words().mid(0, 3), (QStringList{u"create"_s, u"own-copy"_s, u"base=box:own"_s}));
        QVERIFY(!draft()->isDevelopment());
        /* Only a box whose layer can be copied is offered whole. */
        QCOMPARE(draft()->wholeBoxes().size(), 1);
        draft()->setFromBox(u"dev"_s);
        draft()->setSource(NewBox::Clone);
        QCOMPARE(draft()->fromBox(), u"own"_s);
        QCOMPARE(draft()->words().mid(0, 3), (QStringList{u"clone"_s, u"own"_s, u"own-copy"_s}));
    }

    void namesAreCheckedAsTyped()
    {
        put(u"home/.config/kdos/boxes/gone.conf"_s, u"base=image:quay.io/t/debian:13\n"_s);
        put(u"home/.local/share/kdos/boxes/left/home/f"_s, u"x"_s);
        begin();
        draft()->setName(u"-x"_s);
        QVERIFY(!draft()->nameReady());
        QVERIFY(draft()->nameProblem().contains(u"starting with a letter"_s));
        draft()->setName(u"dev"_s);
        QCOMPARE(draft()->nameProblem(), u"There is a box named dev already."_s);
        draft()->setName(u"gone"_s);
        QVERIFY(draft()->nameKept());
        QVERIFY(!draft()->nameReady());
        draft()->setName(u"left"_s);
        QVERIFY(draft()->nameHasData());
        QVERIFY(draft()->nameReady());
        draft()->setName(u"fresh"_s);
        QVERIFY(draft()->nameReady());
        draft()->setTitle(QString(81, u'x'));
        QVERIFY(!draft()->nameReady());
    }

    /* A failed box that is removed again leaves its name free, and the
     * draft is offered again only once the listing says so. */
    void removingWhatWasLeftFreesTheName()
    {
        begin();
        draft()->setName(u"fresh"_s);
        answer(u"create"_s, u"{\"stage\":\"checked\",\"box\":\"fresh\",\"pull\":false,\"bytes\":0}\n"_s);
        draft()->check();
        QTRY_VERIFY(draft()->canCreate());
        answer(u"create"_s, u"{\"stage\":\"created\",\"box\":\"fresh\",\"lane\":\"distrobox\"}\n{\"error\":\"setup-failed\",\"text\":\"x\",\"kept\":true}\n"_s, 70);
        const QString row = u"{\"name\":\"fresh\",\"base\":\"image:quay.io/t/debian:13\",\"state\":\"exited\",\"lane\":\"distrobox\",\"title\":\"\"}"_s;
        answer(u"list"_s, u"["_s + row + u"]\n"_s);
        draft()->create();
        QTRY_COMPARE(draft()->job()->state(), CreateJob::Failed);
        QVERIFY(draft()->job()->leftBox());
        QTRY_VERIFY(!draft()->nameReady());
        answer(u"list"_s, u"[]\n"_s);
        bool ready = false;
        connect(draft()->job(), &CreateJob::stateChanged, this, [this, &ready] {
            ready = draft()->nameReady();
        });
        draft()->removeLeft();
        QTRY_COMPARE(draft()->job()->state(), CreateJob::Idle);
        QVERIFY(ready);
        QVERIFY(!draft()->isRemoving());
        QCOMPARE(calls(u"remove"_s), QStringList{u"kdos-box remove fresh --force --purge --data"_s});
    }

    void aWholeReferenceIsAskedFor()
    {
        QVERIFY(NewBox::imageProblem(u"docker.io/library/debian:13"_s).isEmpty());
        QVERIFY(NewBox::imageProblem(u"localhost/mine"_s).isEmpty());
        QVERIFY(!NewBox::imageProblem(u"debian"_s).isEmpty());
        QVERIFY(!NewBox::imageProblem(u"--privileged"_s).isEmpty());
        QVERIFY(!NewBox::imageProblem(u"library/debian"_s).isEmpty());
    }

    /* The summary is kdos-box's answer, and a download waits for a network. */
    void theSummarySaysWhatIsDownloaded()
    {
        answer(u"create"_s, u"{\"stage\":\"checked\",\"box\":\"debian\",\"lane\":\"distrobox\",\"base\":\"image:quay.io/t/debian:13\",\"pull\":true,\"bytes\":267379373}\n"_s);
        begin();
        draft()->check();
        QTRY_VERIFY(draft()->isChecked());
        QCOMPARE(calls(u"create"_s), QStringList{u"kdos-box create debian base=image:quay.io/t/debian:13 --dry-run --progress=json"_s});
        QVERIFY(draft()->pull());
        QVERIFY(draft()->downloadText().contains(u"255"_s));
        QVERIFY(draft()->canCreate());
        bool online = false;
        draft()->setOnlineProbe([&online] {
            return online;
        });
        QVERIFY(!draft()->canCreate());
        online = true;
        draft()->retryOnline();
        QVERIFY(draft()->canCreate());
        /* An edit makes the answer old. */
        draft()->setName(u"other"_s);
        QVERIFY(!draft()->canCreate());
    }

    void aRefusedCheckNamesItsWayOut()
    {
        answer(u"create"_s, u"{\"error\":\"not-found\",\"text\":\"no such image\",\"kept\":false}\n"_s, 1);
        begin();
        draft()->check();
        QTRY_VERIFY(!draft()->checkProblem().isEmpty());
        QCOMPARE(draft()->checkProblem().value(u"action"_s).toString(), u"source"_s);
        QCOMPARE(draft()->checkProblem().value(u"detail"_s).toString(), u"no such image"_s);
        QVERIFY(!draft()->canCreate());
    }

    void basesThatCannotBeReadAreSaid()
    {
        answer(u"bases"_s, u"{\"distributions\":[],\"packs\":[],\"images\":[],\"boxes\":[]}\n"_s, 1, u"kdos-box: podman does not answer\n"_s);
        begin();
        QVERIFY(draft()->basesError().contains(u"podman does not answer"_s));
        QVERIFY(!draft()->sourceReady());
    }

    /* ── one box ─────────────────────────────────────────────────────── */

    void theListHasTwoSections()
    {
        m_app->refresh();
        QTRY_COMPARE(m_app->list()->count(), 5);
        QStringList seen;
        for (int i = 0; i < 5; ++i) {
            const QModelIndex x = m_app->list()->index(i, 0);
            seen << x.data(Kdos::BoxSections::SectionRole).toString() + u'/' + x.data(Qt::DisplayRole).toString();
        }
        QCOMPARE(seen.mid(0, 3), seen.filter(u"Your Boxes/"_s));
        for (const char *own : {"alien", "Work", "own"}) {
            QVERIFY(seen.contains(u"Your Boxes/"_s + QString::fromLatin1(own)));
        }
        QCOMPARE(seen.filter(u"Application Boxes/"_s).size(), 2);
        m_app->list()->setSearch(u"wor"_s);
        QCOMPARE(m_app->list()->count(), 1);
        open(u"alien"_s);
        QVERIFY(m_app->current().value(u"unmanaged"_s).toBool());
    }

    void startStopAndTheirFailures()
    {
        open(u"app.gimp"_s);
        m_app->startBox();
        QVERIFY(m_app->isBusy());
        QTRY_VERIFY(!m_app->isBusy());
        QCOMPARE(calls(u"start"_s), QStringList{u"kdos-box start app.gimp"_s});
        QCOMPARE(m_app->messageType(), int(BoxesApp::Positive));
        answer(u"stop"_s, QString(), 125, u"kdos-box: podman says no\n"_s);
        m_app->stopBox();
        QTRY_VERIFY(!m_app->isBusy());
        QCOMPARE(m_app->messageType(), int(BoxesApp::Error));
        QVERIFY(m_app->message().contains(u"podman says no"_s));
    }

    void deleteSendsWhatWasTicked_data()
    {
        QTest::addColumn<QString>("box");
        QTest::addColumn<bool>("data");
        QTest::addColumn<QString>("call");
        QTest::newRow("own") << u"dev"_s << false << u"kdos-box remove dev --force --purge"_s;
        QTest::newRow("own and data") << u"dev"_s << true << u"kdos-box remove dev --force --purge --data"_s;
        QTest::newRow("application") << u"app.kate"_s << false << u"kdos-box remove app.kate --force"_s;
        QTest::newRow("pack application and data") << u"app.gimp"_s << true << u"kdos-box remove app.gimp --force --purge --data"_s;
    }

    void deleteSendsWhatWasTicked()
    {
        QFETCH(QString, box);
        QFETCH(bool, data);
        QFETCH(QString, call);
        open(box);
        m_app->deleteBox(data);
        QTRY_VERIFY(!m_app->isBusy());
        QCOMPARE(calls(u"remove"_s), QStringList{call});
        QCOMPARE(m_app->currentBox(), QString());
        QCOMPARE(m_app->messageType(), int(BoxesApp::Positive));
    }

    /* `remove` of a box with no container deletes its profile, and with
     * --purge the image: the installed application's own. */
    void anInstalledApplicationKeepsWhatItNeeds()
    {
        const QString list = u"[{\"name\":\"app.kate\",\"base\":\"image:kdos/app.kate\",\"state\":\"not created\",\"lane\":\"store\",\"title\":\"\",\"image\":\"%1\"}]\n"_s;
        answer(u"list"_s, list.arg(u"present"_s));
        open(u"app.kate"_s);
        QVERIFY(m_app->current().value(u"settingsNeeded"_s).toBool());
        m_app->deleteBox(false);
        QTRY_VERIFY(!m_app->isBusy());
        QVERIFY(calls(u"remove"_s).isEmpty());
        QVERIFY(!m_app->message().isEmpty());
        /* Uninstalled, its settings are only settings. */
        answer(u"list"_s, list.arg(u"absent"_s));
        m_app->refresh();
        QTRY_VERIFY(!m_app->current().value(u"settingsNeeded"_s).toBool());
        m_app->deleteBox(false);
        QTRY_COMPARE(calls(u"remove"_s), QStringList{u"kdos-box remove app.kate --force --purge"_s});
    }

    /* Before the listing has come, nothing says whose box this is. */
    void aBoxNotListedIsNotDeleted()
    {
        QVERIFY(m_app->openBox(u"app.kate"_s));
        m_app->deleteBox(false);
        QTRY_VERIFY(!m_app->isBusy());
        QVERIFY(calls(u"remove"_s).isEmpty());
    }

    void aDeleteThatFailsKeepsThePage()
    {
        answer(u"remove"_s, QString(), 1, u"kdos-box: dev: podman would not remove it\n"_s);
        open(u"dev"_s);
        m_app->deleteBox(true);
        QTRY_VERIFY(!m_app->isBusy());
        QCOMPARE(m_app->currentBox(), u"dev"_s);
        QVERIFY(m_app->message().contains(u"would not remove it"_s));
    }

    void applicationsAndTheMenu()
    {
        answer(u"apps"_s,
               u"[{\"id\":\"a\",\"name\":\"Alpha\",\"comment\":\"\",\"icon\":\"/opt/a.png\",\"terminal\":false,\"nodisplay\":false,\"exported\":false,\"launcher\":\"\"},"
               "{\"id\":\"b\",\"name\":\"Beta\",\"comment\":\"x\",\"icon\":\"b\",\"terminal\":true,\"nodisplay\":false,\"exported\":true,\"launcher\":\"dev.b\"},"
               "{\"id\":\"c\",\"name\":\"Gamma\",\"comment\":\"\",\"icon\":\"c\",\"terminal\":false,\"nodisplay\":true,\"exported\":false,\"launcher\":\"\"},"
               "{\"id\":\"d\",\"name\":\"Delta\",\"comment\":\"\",\"icon\":\"d\",\"terminal\":false,\"nodisplay\":false,\"exported\":false,\"launcher\":\"app.d\"}]\n"_s);
        open(u"dev"_s);
        m_app->loadApps();
        QCOMPARE(m_app->appsLoad(), BoxesApp::Loading);
        QTRY_COMPARE(m_app->appsLoad(), BoxesApp::Loaded);
        Kdos::BoxAppsModel *apps = m_app->apps();
        QCOMPARE(apps->rowCount(), 3);
        QCOMPARE(apps->hiddenCount(), 1);
        apps->setShowHidden(true);
        QCOMPARE(apps->rowCount(), 4);
        apps->setShowHidden(false);
        /* Neither a path of the box's nor a name the theme lacks. */
        QCOMPARE(apps->index(0).data(Kdos::BoxAppsModel::IconRole).toString(), u"application-x-executable"_s);
        QCOMPARE(apps->index(1).data(Kdos::BoxAppsModel::IconRole).toString(), u"application-x-executable"_s);
        QVERIFY(!apps->index(0).data(Kdos::BoxAppsModel::InMenuRole).toBool());
        QVERIFY(apps->index(1).data(Kdos::BoxAppsModel::InMenuRole).toBool());
        QVERIFY(!apps->index(1).data(Kdos::BoxAppsModel::FixedRole).toBool());
        QVERIFY(apps->index(2).data(Kdos::BoxAppsModel::FixedRole).toBool());

        m_app->setInMenu(u"a"_s, true);
        QTRY_COMPARE(calls(u"export"_s), QStringList{u"kdos-box export dev a"_s});
        QTRY_COMPARE(calls(u"apps"_s).size(), 2);
        QTRY_VERIFY(!m_app->isBusy());

        QSignalSpy settled(m_app.get(), &BoxesApp::appsSettled);
        answer(u"unexport"_s, QString(), 1, u"kdos-box: b: not exported\n"_s);
        m_app->setInMenu(u"b"_s, false);
        QTRY_VERIFY(!m_app->isBusy());
        QVERIFY(m_app->message().contains(u"not exported"_s));
        /* The switch is told to show the truth again. */
        QTRY_VERIFY(settled.count() > 0);
    }

    void applicationsThatCannotBeListed()
    {
        answer(u"apps"_s, QString(), 1, u"kdos-box: the box does not answer\n"_s);
        open(u"dev"_s);
        m_app->loadApps();
        QTRY_COMPARE(m_app->appsLoad(), BoxesApp::LoadFailed);
        QVERIFY(m_app->appsError().contains(u"does not answer"_s));
    }

    void packages()
    {
        answer(u"apps"_s, u"[]\n"_s);
        answer(u"install"_s, u"Reading package lists...\nSetting up gimp\n"_s);
        open(u"dev"_s);
        m_app->loadApps();
        QTRY_COMPARE(m_app->appsLoad(), BoxesApp::Loaded);
        QCOMPARE(m_app->packagesProblem(u"gimp  lib:arm64,g++"_s), QString());
        for (const char *bad : {"--force", "/etc/x.deb", "a*", "gimp-", "a;b", "$(x)"}) {
            QVERIFY2(!m_app->packagesProblem(QString::fromLatin1(bad)).isEmpty(), bad);
            m_app->install(QString::fromLatin1(bad));
            QVERIFY(!m_app->isBusy());
        }
        QSignalSpy ended(m_app.get(), &BoxesApp::workEnded);
        m_app->install(u"gimp gedit"_s);
        QVERIFY(m_app->isInstalling());
        QVERIFY(m_app->isWorking());
        QTRY_VERIFY(!m_app->isInstalling());
        QCOMPARE(calls(u"install"_s), QStringList{u"kdos-box install dev gimp gedit"_s});
        QVERIFY(m_app->installLog().contains(u"Setting up gimp"_s));
        QCOMPARE(ended.count(), 1);
        QCOMPARE(ended.first().first().toString(), u"packagesInstalled"_s);
        /* What is listed may have changed. */
        QTRY_COMPARE(calls(u"apps"_s).size(), 2);

        QTRY_VERIFY(!m_app->isBusy());
        answer(u"install"_s, QString(), 100, u"E: Unable to locate package nosuch\n"_s);
        m_app->install(u"nosuch"_s);
        QTRY_VERIFY(!m_app->isInstalling());
        QCOMPARE(m_app->messageType(), int(BoxesApp::Error));
        QVERIFY(m_app->message().contains(u"Unable to locate package nosuch"_s));
        open(u"app.kate"_s);
        QVERIFY(!m_app->packagesNote().isEmpty());
    }

    /* What one box's manager prints is not shown on another's page. */
    void theInstallLogIsItsBoxsOwn()
    {
        answer(u"install"_s, u"Setting up gimp\n"_s);
        put(u"fake/answer/install.hang"_s, QString());
        open(u"dev"_s);
        m_app->install(u"gimp"_s);
        QTRY_VERIFY(m_app->installLog().contains(u"Setting up gimp"_s));
        QVERIFY(m_app->isInstallingHere());
        QVERIFY(m_app->openBox(u"own"_s));
        QCOMPARE(m_app->installLog(), QString());
        QVERIFY(m_app->isInstalling());
        QVERIFY(!m_app->isInstallingHere());
        QVERIFY(m_app->openBox(u"dev"_s));
        QVERIFY(m_app->installLog().contains(u"Setting up gimp"_s));
        QVERIFY(m_app->isInstallingHere());
    }

    void snapshots()
    {
        answer(u"snapshots"_s, u"[{\"tag\":\"one\",\"time\":1790000000,\"bytes\":2048},{\"tag\":\"two\",\"time\":1790000100,\"bytes\":5}]\n"_s);
        open(u"own"_s);
        QCOMPARE(m_app->snapshotsNote(), QString());
        m_app->loadSnapshots();
        QTRY_COMPARE(m_app->snapshotsLoad(), BoxesApp::Loaded);
        QCOMPARE(m_app->snapshots().size(), 2);
        QCOMPARE(m_app->snapshots().first().toMap().value(u"tag"_s).toString(), u"two"_s);

        m_app->takeSnapshot(u"../up"_s);
        QVERIFY(!m_app->isBusy());
        m_app->takeSnapshot(QString());
        QTRY_VERIFY(!m_app->isBusy());
        m_app->takeSnapshot(u"three"_s);
        QTRY_VERIFY(!m_app->isBusy());
        QCOMPARE(calls(u"snapshot "_s), (QStringList{u"kdos-box snapshot own"_s, u"kdos-box snapshot own three"_s}));

        /* kdos-box refuses to roll a running box back. */
        m_app->rollBack(u"one"_s);
        QTRY_VERIFY(!m_app->isBusy());
        QCOMPARE(calls(u"stop"_s), QStringList{u"kdos-box stop own"_s});
        QCOMPARE(calls(u"rollback"_s), QStringList{u"kdos-box rollback own one"_s});
        m_app->deleteSnapshot(u"one"_s);
        QTRY_VERIFY(!m_app->isBusy());
        QCOMPARE(calls(u"snapshot-remove"_s), QStringList{u"kdos-box snapshot-remove own one"_s});

        /* A stop that fails replaces nothing. */
        answer(u"stop"_s, QString(), 1, u"kdos-box: it will not stop\n"_s);
        m_app->rollBack(u"two"_s);
        QTRY_VERIFY(!m_app->isBusy());
        QCOMPARE(calls(u"rollback"_s).size(), 1);
        QVERIFY(m_app->message().contains(u"will not stop"_s));

        for (const char *verb : {"snapshot", "snapshot-remove"}) {
            answer(QString::fromLatin1(verb), QString(), 1, u"kdos-box: no space left\n"_s);
        }
        m_app->takeSnapshot(u"four"_s);
        QTRY_VERIFY(!m_app->isBusy());
        QCOMPARE(m_app->messageType(), int(BoxesApp::Error));
        m_app->deleteSnapshot(u"two"_s);
        QTRY_VERIFY(!m_app->isBusy());
        QCOMPARE(m_app->messageType(), int(BoxesApp::Error));

        /* Another kind of box says why it has none, and is not asked. */
        const qsizetype asked = calls(u"snapshots"_s).size();
        open(u"dev"_s);
        QVERIFY(m_app->snapshotsNote().contains(u"Only a box made from a pack"_s));
        m_app->loadSnapshots();
        QCOMPARE(calls(u"snapshots"_s).size(), asked);
    }

    /* An answer about the box before this one is dropped. */
    void aLateAnswerIsDropped()
    {
        answer(u"apps"_s, u"[{\"id\":\"a\",\"name\":\"Alpha\"}]\n"_s);
        open(u"dev"_s);
        m_app->loadApps();
        QVERIFY(m_app->openBox(u"own"_s));
        QTest::qWait(800);
        QCOMPARE(m_app->appsLoad(), BoxesApp::NotAsked);
        QCOMPARE(m_app->apps()->rowCount(), 0);
    }

    void theListIsReadOnlyWhileWatched()
    {
        QTest::qWait(300);
        QVERIFY(calls(u"list"_s).isEmpty());
        m_app->setWatching(true);
        QTRY_COMPARE(calls(u"list"_s).size(), 1);
        m_app->setWatching(false);
        QVERIFY(!m_app->isWatching());
    }
};

QTEST_MAIN(BoxesAppTest)

#include "boxesapptest.moc"
