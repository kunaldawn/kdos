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
 */

#include "launch.h"

#include <KIO/CommandLauncherJob>

#include <QObject>

namespace Kdos
{

void launchProgram(QObject *parent, const QString &program, const QStringList &args, const QString &desktopName, std::function<void(const QString &error)> done)
{
    auto *job = new KIO::CommandLauncherJob(program, args, parent);
    job->setDesktopName(desktopName);
    QObject::connect(job, &KJob::result, parent, [done = std::move(done)](KJob *j) {
        done(j->error() ? j->errorString() : QString());
    });
    job->start();
}

}
