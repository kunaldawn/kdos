/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-discover — KdosSystemJob against a fake org.freedesktop.sysupdate1
 *
 * The fake is the part of kdos-sysupdated a resumed job speaks to, on the
 * session bus (DISCOVER_TEST_SYSUPDATE): Manager.ListJobs and JobRemoved,
 * a Job's Progress and Cancel, and Target.Install. A slow Install is served
 * from a connection of its own: a call between two objects of one connection
 * is delivered in the process and never waits on the bus's timeout.
 * ---------------------------------
 */

#include "KdosSystemJob.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QPointer>
#include <QSignalSpy>
#include <QTest>
#include <QTimer>

#include <cerrno>

using namespace Qt::StringLiterals;
using namespace Kdos;

struct FakeJobRow {
    quint64 id = 0;
    QString type;
    uint progress = 0;
    QDBusObjectPath path;
};
Q_DECLARE_METATYPE(FakeJobRow)

QDBusArgument &operator<<(QDBusArgument &a, const FakeJobRow &r)
{
    a.beginStructure();
    a << r.id << r.type << r.progress << r.path;
    a.endStructure();
    return a;
}

const QDBusArgument &operator>>(const QDBusArgument &a, FakeJobRow &r)
{
    a.beginStructure();
    a >> r.id >> r.type >> r.progress >> r.path;
    a.endStructure();
    return a;
}

static const auto Service = u"org.freedesktop.sysupdate1"_s;
static const auto ManagerPath = u"/org/freedesktop/sysupdate1"_s;
static const auto AcquirePath = u"/org/freedesktop/sysupdate1/job/_7"_s;
static const auto InstallPath = u"/org/freedesktop/sysupdate1/job/_8"_s;

class FakeManager : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.sysupdate1.Manager")
public:
    QList<FakeJobRow> jobs;

public Q_SLOTS:
    Q_SCRIPTABLE QList<FakeJobRow> ListJobs() const
    {
        return jobs;
    }
};

class FakeJob : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.sysupdate1.Job")
    Q_PROPERTY(uint Progress READ progress)
public:
    uint value = 0;
    int cancels = 0;
    uint progress() const
    {
        return value;
    }

public Q_SLOTS:
    Q_SCRIPTABLE void Cancel()
    {
        cancels++;
    }
};

class FakeTarget : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.sysupdate1.Target")
public:
    int installs = 0;

public Q_SLOTS:
    Q_SCRIPTABLE QString Install(const QString &version, qulonglong flags, qulonglong &id, QDBusObjectPath &path)
    {
        Q_UNUSED(version);
        Q_UNUSED(flags);
        installs++;
        id = 8;
        path = QDBusObjectPath(InstallPath);
        return u"0.3.1"_s;
    }
};

// Install answered only after `delayMs`, as kdos-sysupdated answers once
// polkit's password prompt and the child's first word are both in.
class SlowTarget : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.sysupdate1.Target")
public:
    int delayMs = 0;
    int installs = 0;

public Q_SLOTS:
    Q_SCRIPTABLE QString Install(const QString &version, qulonglong flags, qulonglong &id, QDBusObjectPath &path)
    {
        Q_UNUSED(version);
        Q_UNUSED(flags);
        installs++;
        setDelayedReply(true);
        const QDBusMessage call = message();
        QDBusConnection bus = connection();
        QTimer::singleShot(delayMs, this, [call, bus]() mutable {
            bus.send(call.createReply(QVariantList{u"0.3.1"_s, qulonglong(8), QVariant::fromValue(QDBusObjectPath(InstallPath))}));
        });
        id = 0;
        path = QDBusObjectPath(u"/"_s);
        return QString();
    }
};

class SystemJobTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void initTestCase();
    void init();
    void noJobIsNothingToAdopt();
    void aReplyOfAnotherShapeIsNoJob();
    void anAcquireIsFollowedAndInstalled();
    void aCancelledAcquireEndsCancelled();
    void aFailedInstallIsAnError();
    void anotherJobsEndIsIgnored();
    void aJobGoneBeforeItIsFollowedEnds();
    void anInstallWaitsForItsPassword();

private:
    static void removed(quint64 id, const QString &path, int status, QDBusConnection bus = QDBusConnection::sessionBus());
    static void progress(const QString &path, uint value);
    QList<SysupdateJob> listed();

    FakeManager m_manager;
    FakeJob m_acquire;
    FakeJob m_install;
    FakeTarget m_target;
};

void SystemJobTest::initTestCase()
{
    qputenv("DISCOVER_TEST_SYSUPDATE", "1");
    qDBusRegisterMetaType<FakeJobRow>();
    qDBusRegisterMetaType<QList<FakeJobRow>>();
    QDBusConnection bus = QDBusConnection::sessionBus();
    QVERIFY2(bus.isConnected(), "no session bus");
    QVERIFY(bus.registerService(Service));
    const auto opts = QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportAllProperties;
    QVERIFY(bus.registerObject(ManagerPath, &m_manager, opts));
    QVERIFY(bus.registerObject(AcquirePath, &m_acquire, opts));
    QVERIFY(bus.registerObject(InstallPath, &m_install, opts));
    QVERIFY(bus.registerObject(u"/org/freedesktop/sysupdate1/target/host"_s, &m_target, opts));
}

void SystemJobTest::init()
{
    m_manager.jobs.clear();
    m_acquire.value = 0;
    m_acquire.cancels = 0;
    m_install.value = 0;
    m_target.installs = 0;
}

// Sent from the connection that owns the name: the job's subscription
// matches the name's owner.
void SystemJobTest::removed(quint64 id, const QString &path, int status, QDBusConnection bus)
{
    QDBusMessage s = QDBusMessage::createSignal(ManagerPath, u"org.freedesktop.sysupdate1.Manager"_s, u"JobRemoved"_s);
    s << id << QVariant::fromValue(QDBusObjectPath(path)) << status;
    bus.send(s);
}

void SystemJobTest::progress(const QString &path, uint value)
{
    QDBusMessage s = QDBusMessage::createSignal(path, u"org.freedesktop.DBus.Properties"_s, u"PropertiesChanged"_s);
    s << u"org.freedesktop.sysupdate1.Job"_s << QVariantMap{{u"Progress"_s, value}} << QStringList();
    QDBusConnection::sessionBus().send(s);
}

QList<SysupdateJob> SystemJobTest::listed()
{
    // listSystemJobs calls back only for a job, so an empty answer is the
    // absence of a call within the wait.
    QList<SysupdateJob> got;
    QObject owner;
    listSystemJobs(&owner, sysupdateBus(), [&](const SysupdateJob &job) {
        got << job;
    });
    QTest::qWait(500);
    return got;
}

void SystemJobTest::noJobIsNothingToAdopt()
{
    QVERIFY(listed().isEmpty());
}

void SystemJobTest::aReplyOfAnotherShapeIsNoJob()
{
    QDBusMessage call = QDBusMessage::createMethodCall(Service, ManagerPath, u"org.freedesktop.sysupdate1.Manager"_s, u"ListJobs"_s);
    QDBusMessage wrong = call.createReply(QVariantList{u"acquire"_s, 7u});
    QVERIFY(parseListJobs(wrong).isEmpty());
    QVERIFY(parseListJobs(call.createErrorReply(u"org.freedesktop.DBus.Error.ServiceUnknown"_s, u"gone"_s)).isEmpty());
}

void SystemJobTest::anAcquireIsFollowedAndInstalled()
{
    m_manager.jobs = {FakeJobRow{7, u"acquire"_s, 40, QDBusObjectPath(AcquirePath)}};
    m_acquire.value = 55;
    const QList<SysupdateJob> jobs = listed();
    QCOMPARE(jobs.size(), 1);
    QCOMPARE(jobs.constFirst().id, quint64(7));
    QCOMPARE(jobs.constFirst().type, u"acquire"_s);
    QCOMPARE(jobs.constFirst().path, AcquirePath);

    QPointer<KdosSystemJob> t = new KdosSystemJob(nullptr, sysupdateBus(), jobs.constFirst());
    QSignalSpy armed(t.data(), &KdosSystemJob::armed);
    QSignalSpy statuses(t.data(), &Transaction::statusChanged);
    QCOMPARE(t->status(), Transaction::DownloadingStatus);
    QVERIFY(t->isCancellable());
    QVERIFY(t->resource() == nullptr);
    QVERIFY(!t->name().isEmpty());
    // The Progress it missed, read once; then each change.
    QTRY_COMPARE(t->progress(), 55);
    progress(AcquirePath, 70);
    QTRY_COMPARE(t->progress(), 70);

    removed(7, AcquirePath, 0);
    QTRY_COMPARE(m_target.installs, 1);
    QCOMPARE(t->status(), Transaction::CommittingStatus);
    QVERIFY(!t->isCancellable());
    QTRY_COMPARE(t->jobPath(), InstallPath);
    progress(InstallPath, 90);
    QTRY_COMPARE(t->progress(), 90);

    removed(8, InstallPath, 0);
    QTRY_COMPARE(armed.size(), 1);
    QTRY_VERIFY(!statuses.isEmpty() && statuses.constLast().at(0).value<Transaction::Status>() == Transaction::DoneStatus);
    delete t.data();
}

void SystemJobTest::aCancelledAcquireEndsCancelled()
{
    QPointer<KdosSystemJob> t = new KdosSystemJob(nullptr, sysupdateBus(), SysupdateJob{7, u"acquire"_s, 10, AcquirePath});
    QSignalSpy armed(t.data(), &KdosSystemJob::armed);
    QSignalSpy statuses(t.data(), &Transaction::statusChanged);
    t->cancel();
    QTRY_COMPARE(m_acquire.cancels, 1);
    removed(7, AcquirePath, -ECANCELED);
    QTRY_VERIFY(!statuses.isEmpty() && statuses.constLast().at(0).value<Transaction::Status>() == Transaction::CancelledStatus);
    QCOMPARE(m_target.installs, 0);
    QCOMPARE(armed.size(), 0);
    delete t.data();
}

void SystemJobTest::aFailedInstallIsAnError()
{
    QPointer<KdosSystemJob> t = new KdosSystemJob(nullptr, sysupdateBus(), SysupdateJob{8, u"install"_s, 95, InstallPath});
    QSignalSpy armed(t.data(), &KdosSystemJob::armed);
    QSignalSpy statuses(t.data(), &Transaction::statusChanged);
    QCOMPARE(t->status(), Transaction::CommittingStatus);
    QVERIFY(!t->isCancellable());
    removed(8, InstallPath, 1);
    QTRY_VERIFY(!statuses.isEmpty() && statuses.constLast().at(0).value<Transaction::Status>() == Transaction::DoneWithErrorStatus);
    QCOMPARE(armed.size(), 0);
    delete t.data();
}

void SystemJobTest::anotherJobsEndIsIgnored()
{
    QPointer<KdosSystemJob> t = new KdosSystemJob(nullptr, sysupdateBus(), SysupdateJob{7, u"acquire"_s, 10, AcquirePath});
    removed(3, u"/org/freedesktop/sysupdate1/job/_3"_s, 0);
    QTest::qWait(300);
    QCOMPARE(t->status(), Transaction::DownloadingStatus);
    QCOMPARE(m_target.installs, 0);
    delete t.data();
}

void SystemJobTest::aJobGoneBeforeItIsFollowedEnds()
{
    // Listed, then ended before the subscription: no object answers at its
    // path and no JobRemoved will come.
    QPointer<KdosSystemJob> t = new KdosSystemJob(nullptr, sysupdateBus(), SysupdateJob{9, u"acquire"_s, 30, u"/org/freedesktop/sysupdate1/job/_9"_s});
    QSignalSpy statuses(t.data(), &Transaction::statusChanged);
    QTRY_VERIFY(!statuses.isEmpty() && statuses.constLast().at(0).value<Transaction::Status>() == Transaction::DoneStatus);
    QCOMPARE(m_target.installs, 0);
    delete t.data();
}

void SystemJobTest::anInstallWaitsForItsPassword()
{
    // D-Bus ends a call with no reply after 25 s unless the caller says
    // otherwise; the password prompt is open longer than that here.
    QDBusConnection main = QDBusConnection::sessionBus();
    QDBusConnection peer = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"slow-sysupdate"_s);
    QVERIFY(peer.isConnected());
    SlowTarget slow;
    slow.delayMs = 30 * 1000;
    FakeJob install;
    const auto opts = QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportAllProperties;
    QVERIFY(main.unregisterService(Service));
    QVERIFY(peer.registerService(Service));
    QVERIFY(peer.registerObject(u"/org/freedesktop/sysupdate1/target/host"_s, &slow, opts));
    QVERIFY(peer.registerObject(InstallPath, &install, opts));
    QVERIFY(peer.registerObject(AcquirePath, &m_acquire, opts));

    QPointer<KdosSystemJob> t = new KdosSystemJob(nullptr, sysupdateBus(), SysupdateJob{7, u"acquire"_s, 10, AcquirePath});
    QSignalSpy messages(t.data(), &Transaction::passiveMessage);
    QSignalSpy statuses(t.data(), &Transaction::statusChanged);
    QTest::qWait(300);
    removed(7, AcquirePath, 0, peer);
    QTRY_COMPARE(slow.installs, 1);
    // A failed call ends the transaction, which may delete it.
    QTRY_VERIFY_WITH_TIMEOUT(!t || !messages.isEmpty() || t->jobPath() == InstallPath, slow.delayMs + 5000);
    QVERIFY2(messages.isEmpty(), qPrintable(messages.isEmpty() ? QString() : messages.constFirst().at(0).toString()));
    QVERIFY(t);
    QCOMPARE(t->jobPath(), InstallPath);
    QCOMPARE(t->status(), Transaction::CommittingStatus);
    for (const QList<QVariant> &s : std::as_const(statuses))
        QVERIFY(s.at(0).value<Transaction::Status>() != Transaction::DoneWithErrorStatus);
    delete t.data();

    peer.unregisterObject(AcquirePath);
    peer.unregisterObject(InstallPath);
    peer.unregisterObject(u"/org/freedesktop/sysupdate1/target/host"_s);
    QVERIFY(peer.unregisterService(Service));
    QDBusConnection::disconnectFromBus(u"slow-sysupdate"_s);
    QVERIFY(main.registerService(Service));
}

QTEST_GUILESS_MAIN(SystemJobTest)

#include "systemjobtest.moc"
