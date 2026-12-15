/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-discover — KdosSystemJob: a running system update, taken up again
 * ---------------------------------
 */

#include "KdosSystemJob.h"
#include "libdiscover_kdos_debug.h"

#include <KLocalizedString>

#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>

#include <cerrno>
#include <limits>

using namespace Qt::StringLiterals;

namespace Kdos
{

static const auto Service = u"org.freedesktop.sysupdate1"_s;
static const auto ManagerPath = u"/org/freedesktop/sysupdate1"_s;
static const auto ManagerInterface = u"org.freedesktop.sysupdate1.Manager"_s;
static const auto HostPath = u"/org/freedesktop/sysupdate1/target/host"_s;
static const auto TargetInterface = u"org.freedesktop.sysupdate1.Target"_s;
static const auto JobInterface = u"org.freedesktop.sysupdate1.Job"_s;
static const auto PropertiesInterface = u"org.freedesktop.DBus.Properties"_s;

// Install and Cancel are answered only once polkit has decided, which can
// wait for a password, and kdos-sysupdated carries the update on whatever
// became of the call: a call that gave up first would end in an error for an
// update that succeeds. D-Bus ends a call at 25 s by default, less time than
// a person may take to type a password; INT_MAX is libdbus's
// DBUS_TIMEOUT_INFINITE.
static constexpr int AuthorizedCallTimeout = std::numeric_limits<int>::max();

QDBusConnection sysupdateBus()
{
    if (qEnvironmentVariableIntValue("DISCOVER_TEST_SYSUPDATE"))
        return QDBusConnection::sessionBus();
    return QDBusConnection::systemBus();
}

QList<SysupdateJob> parseListJobs(const QDBusMessage &reply)
{
    QList<SysupdateJob> jobs;
    if (reply.type() != QDBusMessage::ReplyMessage || reply.signature() != "a(tsuo)"_L1 || reply.arguments().isEmpty())
        return jobs;
    const QDBusArgument arg = reply.arguments().constFirst().value<QDBusArgument>();
    arg.beginArray();
    while (!arg.atEnd()) {
        SysupdateJob job;
        QDBusObjectPath path;
        arg.beginStructure();
        arg >> job.id >> job.type >> job.progress >> path;
        arg.endStructure();
        job.path = path.path();
        if (job.type == "acquire"_L1 || job.type == "install"_L1)
            jobs << job;
    }
    arg.endArray();
    return jobs;
}

void listSystemJobs(QObject *owner, const QDBusConnection &bus, std::function<void(const SysupdateJob &)> adopt)
{
    const QDBusMessage call = QDBusMessage::createMethodCall(Service, ManagerPath, ManagerInterface, u"ListJobs"_s);
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(call), owner);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, owner, [adopt](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QList<SysupdateJob> jobs = parseListJobs(w->reply());
        // kdos-sysupdated runs one job at a time.
        if (!jobs.isEmpty())
            adopt(jobs.constFirst());
    });
}

KdosSystemJob::KdosSystemJob(QObject *parent, const QDBusConnection &bus, const SysupdateJob &job)
    : Transaction(nullptr, InstallRole)
    , m_bus(bus)
    , m_acquire(job.type == "acquire"_L1)
{
    setParent(parent);
    m_bus.connect(Service, ManagerPath, ManagerInterface, u"JobRemoved"_s, this, SLOT(jobRemoved(qulonglong, QDBusObjectPath, int)));
    follow(job.path);
    setProgress(int(job.progress));
    setCancellable(m_acquire);
    setStatus(m_acquire ? DownloadingStatus : CommittingStatus);
}

QString KdosSystemJob::name() const
{
    return i18nc("@info a transaction's name", "System update");
}

QVariant KdosSystemJob::icon() const
{
    return u"system-software-update"_s;
}

QString KdosSystemJob::jobPath() const
{
    return m_path;
}

// The job's Progress, from its PropertiesChanged; read once now, since it
// moved while nothing was listening.
void KdosSystemJob::follow(const QString &path)
{
    if (!m_path.isEmpty())
        m_bus.disconnect(Service, m_path, PropertiesInterface, u"PropertiesChanged"_s, this, SLOT(propertiesChanged(QString, QVariantMap, QStringList)));
    m_path = path;
    m_bus.connect(Service, m_path, PropertiesInterface, u"PropertiesChanged"_s, this, SLOT(propertiesChanged(QString, QVariantMap, QStringList)));
    readProgress();
}

void KdosSystemJob::readProgress()
{
    QDBusMessage get = QDBusMessage::createMethodCall(Service, m_path, PropertiesInterface, u"Get"_s);
    get << JobInterface << u"Progress"_s;
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(get), this);
    const QString path = m_path;
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, path](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusPendingReply<QDBusVariant> reply = *w;
        if (path != m_path || status() >= DoneStatus)
            return;
        if (!reply.isError()) {
            setProgress(int(reply.value().variant().toUInt()));
            return;
        }
        // The job ended between ListJobs and the subscription, so its
        // JobRemoved was never seen and will not come: the transaction is
        // ended rather than left at its last percentage for good. How it
        // ended is not known; the next refresh shows the slots as they are.
        if (reply.error().type() == QDBusError::UnknownObject || reply.error().type() == QDBusError::UnknownMethod
            || reply.error().type() == QDBusError::UnknownInterface) {
            qCWarning(LIBDISCOVER_BACKEND_KDOS_LOG) << "System update job" << path << "ended before it was followed";
            setStatus(DoneStatus);
        }
    });
}

void KdosSystemJob::propertiesChanged(const QString &interface, const QVariantMap &changed, const QStringList &invalidated)
{
    if (interface != JobInterface)
        return;
    if (changed.contains(u"Progress"_s))
        setProgress(int(changed.value(u"Progress"_s).toUInt()));
    else if (invalidated.contains(u"Progress"_s))
        readProgress();
}

void KdosSystemJob::jobRemoved(qulonglong id, const QDBusObjectPath &path, int status)
{
    Q_UNUSED(id);
    if (path.path() != m_path || this->status() >= DoneStatus)
        return;
    if (m_acquire) {
        if (status == 0) {
            install();
            return;
        }
        setStatus(status == -ECANCELED ? CancelledStatus : DoneWithErrorStatus);
        return;
    }
    if (status == 0)
        Q_EMIT armed();
    setStatus(status == 0 ? DoneStatus : DoneWithErrorStatus);
}

void KdosSystemJob::install()
{
    m_acquire = false;
    setCancellable(false);
    setStatus(CommittingStatus);
    QDBusMessage call = QDBusMessage::createMethodCall(Service, HostPath, TargetInterface, u"Install"_s);
    call << QString() << quint64(0);
    call.setInteractiveAuthorizationAllowed(true);
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call, AuthorizedCallTimeout), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusPendingReply<QString, quint64, QDBusObjectPath> reply = *w;
        if (reply.isError()) {
            qCWarning(LIBDISCOVER_BACKEND_KDOS_LOG) << "Install after a resumed acquire:" << reply.error().message();
            Q_EMIT passiveMessage(reply.error().message());
            setStatus(DoneWithErrorStatus);
            return;
        }
        follow(reply.argumentAt<2>().path());
    });
}

// The daemon lets the client that started a job cancel it without asking
// again; this Discover is not that client, so polkit may ask.
void KdosSystemJob::cancel()
{
    if (!m_acquire)
        return;
    setCancellable(false);
    QDBusMessage call = QDBusMessage::createMethodCall(Service, m_path, JobInterface, u"Cancel"_s);
    call.setInteractiveAuthorizationAllowed(true);
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call, AuthorizedCallTimeout), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        if (w->isError()) {
            Q_EMIT passiveMessage(w->error().message());
            setCancellable(m_acquire);
        }
    });
}

}
