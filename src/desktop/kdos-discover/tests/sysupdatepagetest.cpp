/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-discover — Discover's Updates page against a fake kdos-sysupdated
 *
 * The system update is Discover's own systemdsysupdate backend, patched by
 * the discover port; this drives the installed plugin the way the Updates
 * page does (ResourcesUpdatesModel, UpdateModel) and reads the page's state
 * from the same properties UpdatesPage.qml reads, in its order: progressing,
 * fetching, has-updates, reboot. A row whose update is done is filtered out
 * of the page's list, so "has-updates" with every row done is a blank page.
 *
 * The fake is the part of kdos-sysupdated the backend speaks to, on the
 * session bus (DISCOVER_TEST_SYSUPDATE): Manager.ListTargets and JobRemoved,
 * Target.GetVersion, CheckNew, GetAppStream, Acquire and Install, and
 * io.kdos.Slots1's State. An acquire ends in the status the test sets; an
 * install that ends well arms the other slot and announces State after its
 * JobRemoved, in the daemon's order.
 * ---------------------------------
 */

#include <Transaction/TransactionModel.h>
#include <UpdateModel/UpdateModel.h>
#include <resources/AbstractBackendUpdater.h>
#include <resources/AbstractResourcesBackend.h>
#include <resources/ResourcesModel.h>
#include <resources/ResourcesUpdatesModel.h>

#include <QDBusAbstractAdaptor>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QUrl>

using namespace Qt::StringLiterals;

struct FakeTargetRow {
    QString klass;
    QString name;
    QDBusObjectPath path;
};
Q_DECLARE_METATYPE(FakeTargetRow)

QDBusArgument &operator<<(QDBusArgument &a, const FakeTargetRow &r)
{
    a.beginStructure();
    a << r.klass << r.name << r.path;
    a.endStructure();
    return a;
}

const QDBusArgument &operator>>(const QDBusArgument &a, FakeTargetRow &r)
{
    a.beginStructure();
    a >> r.klass >> r.name >> r.path;
    a.endStructure();
    return a;
}

static const auto Service = u"org.freedesktop.sysupdate1"_s;
static const auto ManagerPath = u"/org/freedesktop/sysupdate1"_s;
static const auto HostPath = u"/org/freedesktop/sysupdate1/target/host"_s;
static const auto SlotsService = u"io.kdos.Slots1"_s;
static const auto SlotsPath = u"/io/kdos/Slots1"_s;

static const auto Running = u"0.3+122038ce6ba0"_s;
static const auto Offered = u"122038ce6ba0"_s;

// The daemon's state, shared by every object of the fake.
struct Daemon {
    quint64 nextJob = 1;
    int acquireStatus = 0;
    int installStatus = 0;
    QString armedVersion;
    QVariantMap state;
    QString appStreamUrl;
};

static void sendJobRemoved(quint64 id, const QString &path, int status)
{
    QDBusMessage s = QDBusMessage::createSignal(ManagerPath, u"org.freedesktop.sysupdate1.Manager"_s, u"JobRemoved"_s);
    s << QVariant::fromValue(qulonglong(id)) << QVariant::fromValue(QDBusObjectPath(path)) << status;
    QDBusConnection::sessionBus().send(s);
}

static void announceState(const QVariantMap &state)
{
    QDBusMessage s = QDBusMessage::createSignal(SlotsPath, u"org.freedesktop.DBus.Properties"_s, u"PropertiesChanged"_s);
    s << SlotsService << QVariantMap{{u"State"_s, QVariant::fromValue(state)}} << QStringList();
    QDBusConnection::sessionBus().send(s);
}

// The backend's isValid() pings the manager and waits for the answer; a
// call within one connection is delivered in the process, where nothing
// answers Peer on the bus's behalf.
class FakePeer : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.DBus.Peer")
public:
    explicit FakePeer(QObject *parent)
        : QDBusAbstractAdaptor(parent)
    {
    }

public Q_SLOTS:
    void Ping()
    {
    }
};

class FakeManager : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.sysupdate1.Manager")
public:
    FakeManager()
    {
        new FakePeer(this);
    }

public Q_SLOTS:
    Q_SCRIPTABLE QList<FakeTargetRow> ListTargets() const
    {
        return {FakeTargetRow{u"host"_s, u"host"_s, QDBusObjectPath(HostPath)}};
    }
};

class FakeTarget : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.sysupdate1.Target")
public:
    explicit FakeTarget(Daemon *d)
        : m_d(d)
    {
    }
    int acquires = 0;
    int installs = 0;

public Q_SLOTS:
    Q_SCRIPTABLE QString GetVersion() const
    {
        return Running + u" (slot A)"_s;
    }
    Q_SCRIPTABLE QString CheckNew() const
    {
        return Offered;
    }
    Q_SCRIPTABLE QStringList GetAppStream() const
    {
        return {m_d->appStreamUrl};
    }
    Q_SCRIPTABLE QString Acquire(const QString &version, qulonglong flags, qulonglong &id, QDBusObjectPath &path)
    {
        Q_UNUSED(version);
        Q_UNUSED(flags);
        acquires++;
        return startJob(m_d->acquireStatus, false, id, path);
    }
    Q_SCRIPTABLE QString Install(const QString &version, qulonglong flags, qulonglong &id, QDBusObjectPath &path)
    {
        Q_UNUSED(version);
        Q_UNUSED(flags);
        installs++;
        return startJob(m_d->installStatus, true, id, path);
    }

private:
    QString startJob(int status, bool install, qulonglong &id, QDBusObjectPath &path)
    {
        id = m_d->nextJob++;
        const QString jobPath = u"/org/freedesktop/sysupdate1/job/_%1"_s.arg(id);
        path = QDBusObjectPath(jobPath);
        Daemon *d = m_d;
        const quint64 jobId = id;
        QTimer::singleShot(20, this, [d, jobId, jobPath, status, install] {
            sendJobRemoved(jobId, jobPath, status);
            if (install && status == 0) {
                d->state = QVariantMap{{u"rebootRequired"_s, true},
                                       {u"phase"_s, u"armed"_s},
                                       {u"version"_s, d->armedVersion},
                                       {u"job"_s, QString()}};
                announceState(d->state);
            }
        });
        return Offered;
    }

    Daemon *m_d;
};

class FakeSlots : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.kdos.Slots1")
    Q_PROPERTY(QVariantMap State READ state)
public:
    explicit FakeSlots(Daemon *d)
        : m_d(d)
    {
    }
    QVariantMap state() const
    {
        return m_d->state;
    }

private:
    Daemon *m_d;
};

class SysupdatePageTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();
    void aFailedUpdateStaysListed();
    void anInstalledUpdateOffersTheRestart_data();
    void anInstalledUpdateOffersTheRestart();

private:
    QString pageState() const;
    int visibleRows() const;
    void updateAll();

    Daemon m_daemon;
    FakeManager m_manager;
    FakeTarget m_target{&m_daemon};
    FakeSlots m_slots{&m_daemon};
    QTemporaryDir m_dir;
    ResourcesModel *m_model = nullptr;
    AbstractResourcesBackend *m_backend = nullptr;
    ResourcesUpdatesModel *m_updates = nullptr;
    UpdateModel *m_page = nullptr;
};

void SysupdatePageTest::initTestCase()
{
    qputenv("DISCOVER_TEST_SYSUPDATE", "1");
    QStandardPaths::setTestModeEnabled(true);
    qDBusRegisterMetaType<FakeTargetRow>();
    qDBusRegisterMetaType<QList<FakeTargetRow>>();
    QDBusConnection bus = QDBusConnection::sessionBus();
    QVERIFY2(bus.isConnected(), "no session bus");
    QVERIFY(bus.registerService(Service));
    QVERIFY(bus.registerService(SlotsService));
    const auto opts = QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportAllProperties;
    QVERIFY(bus.registerObject(ManagerPath, &m_manager, opts | QDBusConnection::ExportAdaptors));
    QVERIFY(bus.registerObject(HostPath, &m_target, opts));
    QVERIFY(bus.registerObject(SlotsPath, &m_slots, opts));

    QVERIFY(m_dir.isValid());
    QFile xml(m_dir.filePath(u"kdos.xml"_s));
    QVERIFY(xml.open(QIODevice::WriteOnly));
    xml.write(R"(<?xml version="1.0" encoding="UTF-8"?>
<component type="operating-system">
  <id>io.kdos.system</id>
  <name>KDOS</name>
  <summary>The system</summary>
  <metadata_license>CC0-1.0</metadata_license>
  <releases>
    <release version="122038ce6ba0" date="2026-12-18"/>
  </releases>
</component>
)");
    xml.close();
    m_daemon.appStreamUrl = QUrl::fromLocalFile(xml.fileName()).toString();
}

// One Discover per test: the backend, the models and the updater's memory
// of earlier updates are all made afresh, as a Discover started again is.
void SysupdatePageTest::init()
{
    m_daemon.acquireStatus = 0;
    m_daemon.installStatus = 0;
    m_daemon.armedVersion = Offered;
    m_daemon.state = QVariantMap{{u"rebootRequired"_s, false}, {u"phase"_s, u"idle"_s}, {u"job"_s, QString()}};

    m_model = new ResourcesModel(u"systemdsysupdate-backend"_s, this);
    const auto backends = m_model->backends();
    QCOMPARE(backends.size(), 1);
    m_backend = backends.constFirst();
    m_updates = new ResourcesUpdatesModel(this);
    m_page = new UpdateModel(this);
    m_page->setBackend(m_updates);
    m_updates->prepare();
    QTRY_COMPARE(m_backend->updatesCount(), 1);
    QTRY_COMPARE(pageState(), u"has-updates"_s);
    QCOMPARE(visibleRows(), 1);
}

void SysupdatePageTest::cleanup()
{
    delete m_page;
    delete m_updates;
    delete m_model;
    m_page = nullptr;
    m_updates = nullptr;
    m_model = nullptr;
    m_backend = nullptr;
}

// UpdatesPage.qml's `state`, as far as these updates take it.
QString SysupdatePageTest::pageState() const
{
    if (m_updates->isProgressing())
        return u"progressing"_s;
    if (m_updates->isFetching())
        return u"fetching"_s;
    if (m_page->hasUpdates())
        return u"has-updates"_s;
    if (m_updates->needsReboot())
        return u"reboot"_s;
    return u"uptodate"_s;
}

// The rows the page's list shows: its proxy filters out the done ones.
int SysupdatePageTest::visibleRows() const
{
    int n = 0;
    for (int i = 0; i < m_page->rowCount(); i++)
        n += m_page->index(i, 0).data(UpdateModel::ResourceStateIsDoneRole).toBool() ? 0 : 1;
    return n;
}

// Update All, as the page's action runs it, to its end.
void SysupdatePageTest::updateAll()
{
    m_updates->prepare();
    m_updates->updateAll();
    QTRY_VERIFY(m_updates->isProgressing());
    QTRY_VERIFY(!m_updates->isProgressing());
    QTRY_VERIFY(TransactionModel::global()->rowCount() == 0);
}

void SysupdatePageTest::aFailedUpdateStaysListed()
{
    m_daemon.acquireStatus = 1;
    updateAll();
    QTRY_COMPARE(pageState(), u"has-updates"_s);
    QCOMPARE(visibleRows(), 1);
    QVERIFY(!m_updates->needsReboot());
}

// After the update is in the other slot the page says so and offers the
// restart — whether the update is the first this Discover ran or follows
// ones that failed, and whether the armed slot names a newer version or,
// after a package update at the same tree, the running one.
void SysupdatePageTest::anInstalledUpdateOffersTheRestart_data()
{
    QTest::addColumn<int>("failures");
    QTest::addColumn<QString>("armed");
    QTest::newRow("first, newer") << 0 << Offered;
    QTest::newRow("after two failures, newer") << 2 << Offered;
    QTest::newRow("first, same version") << 0 << Running;
    QTest::newRow("after two failures, same version") << 2 << Running;
}

void SysupdatePageTest::anInstalledUpdateOffersTheRestart()
{
    QFETCH(int, failures);
    QFETCH(QString, armed);
    m_daemon.armedVersion = armed;

    m_daemon.acquireStatus = 1;
    for (int i = 0; i < failures; i++) {
        updateAll();
        QTRY_COMPARE(pageState(), u"has-updates"_s);
        QCOMPARE(visibleRows(), 1);
    }

    m_daemon.acquireStatus = 0;
    updateAll();
    QTRY_VERIFY(m_updates->needsReboot());
    QTRY_COMPARE(pageState(), u"reboot"_s);
    // Still so once the State the install's end announced has been read.
    QTest::qWait(200);
    QCOMPARE(pageState(), u"reboot"_s);
    QCOMPARE(m_page->rowCount(), 0);
}

QTEST_GUILESS_MAIN(SysupdatePageTest)

#include "sysupdatepagetest.moc"
