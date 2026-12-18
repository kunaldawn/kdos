/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-discover — the system update a Discover before this one started
 *
 * Discover's SystemdSysupdate backend follows only the job its own Update
 * button started, and lists no job when it starts. kdos-sysupdated keeps
 * running an update whose Discover was closed, so a Discover opened again
 * asks the daemon's ListJobs and shows the job it answers as a transaction
 * of its own: the daemon's Progress as the bar, Job.Cancel as Cancel.
 *
 * AN ACQUIRE THAT ENDS WELL IS INSTALLED, which is what the Update button
 * that started it would have done next: Target.Install, the short arm of
 * the slot just filled, then a restart is offered (armed()). An acquire
 * that failed or was cancelled ends the transaction so; an install found
 * running is followed to its end. A job gone before it could be followed
 * (no object at its path) ends the transaction, since its JobRemoved has
 * already been sent.
 *
 * DISCOVER_TEST_SYSUPDATE puts the daemon on the session bus, as it does
 * for Discover's own backend.
 * ---------------------------------
 */

#pragma once

#include <Transaction/Transaction.h>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QList>
#include <QString>

#include <functional>

namespace Kdos
{

// One row of Manager.ListJobs: a(tsuo), the id, the type ("acquire" or
// "install"), the progress in percent and the job's object path.
struct SysupdateJob {
    quint64 id = 0;
    QString type;
    uint progress = 0;
    QString path;
};

// The bus org.freedesktop.sysupdate1 is on.
QDBusConnection sysupdateBus();

// The jobs a ListJobs reply names; none for an error or another shape.
QList<SysupdateJob> parseListJobs(const QDBusMessage &reply);

// Asks the daemon for its running job and, when it has one, hands it to
// `adopt`. Nothing happens when the daemon is not there or has no job.
void listSystemJobs(QObject *owner, const QDBusConnection &bus, std::function<void(const SysupdateJob &)> adopt);

class KdosSystemJob : public Transaction
{
    Q_OBJECT
public:
    KdosSystemJob(QObject *parent, const QDBusConnection &bus, const SysupdateJob &job);

    QString name() const override;
    QVariant icon() const override;
    void cancel() override;

    QString jobPath() const;

Q_SIGNALS:
    // The install ended with status 0: the slot is armed for the next boot.
    void armed();

private Q_SLOTS:
    void jobRemoved(qulonglong id, const QDBusObjectPath &path, int status);
    void propertiesChanged(const QString &interface, const QVariantMap &changed, const QStringList &invalidated);

private:
    void follow(const QString &path);
    void install();
    void readProgress();

    QDBusConnection m_bus;
    QString m_path;
    bool m_acquire = false;
};

}
