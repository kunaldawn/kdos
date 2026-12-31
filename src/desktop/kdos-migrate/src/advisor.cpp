/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   advisor — see advisor.h
 */

#include "advisor.h"

#include <KIO/ApplicationLauncherJob>
#include <KLocalizedString>
#include <KService>

#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace Kdos
{

Advisor::Advisor(QObject *parent)
    : QObject(parent)
{
    QFile f(QStandardPaths::locate(QStandardPaths::GenericDataLocation, u"kdos/windows-programs.tsv"_s));
    if (!f.fileName().isEmpty() && f.open(QIODevice::ReadOnly)) {
        m_rows = parsePrograms(f.readAll());
    }
}

void Advisor::setRows(const QList<ProgramRow> &rows)
{
    m_rows = rows;
}

void Advisor::setFile(const QString &path)
{
    m_path = path;
    m_row = programFor(m_rows, path);
    Q_EMIT changed();
}

QString Advisor::file() const
{
    return QFileInfo(m_path).fileName();
}

bool Advisor::installed() const
{
    return !m_row.entry.isEmpty() && KService::serviceByStorageId(m_row.entry);
}

QString Advisor::heading() const
{
    switch (m_row.lane) {
    case ProgramRow::Port:
    case ProgramRow::Box:
    case ProgramRow::Web:
        return installed() ? i18nc("@title %1 is a program", "%1 is already on this computer", m_row.name)
                           : i18nc("@title %1 is a program", "Use %1 instead", m_row.name);
    case ProgramRow::None:
        return i18nc("@title", "You do not need this file");
    case ProgramRow::Unknown:
        break;
    }
    return i18nc("@title", "This is a Windows program");
}

QString Advisor::text() const
{
    switch (m_row.lane) {
    case ProgramRow::Port:
    case ProgramRow::Box:
        if (installed()) {
            return i18nc("@info %1 is a file, %2 a program", "%1 installs %2 on Windows. KDOS has %3 for that, and you can open it now.", file(), m_row.program, m_row.name);
        }
        return i18nc("@info %1 is a file, %2 a program", "%1 installs %2 on Windows. For KDOS, get %3 from Discover: it is made for this system and is updated with it.", file(), m_row.program, m_row.name);
    case ProgramRow::Web:
        return i18nc("@info %1 is a file, %2 and %3 programs", "%1 installs %2 on Windows. On KDOS, %3 can be a web app: its site in a window of its own, with an entry in the menu.", file(), m_row.program, m_row.name);
    case ProgramRow::None:
        return i18nc("@info %1 is a file, %2 what it is, such as A Windows driver", "%1: %2.", file(), m_row.program);
    case ProgramRow::Unknown:
        break;
    }
    return i18nc("@info %1 is a file", "%1 is made for Windows, and KDOS programs come from Discover. Look there first: many programs have a version for this system, or one that does the same job.", file());
}

QString Advisor::note() const
{
    return m_row.note;
}

QString Advisor::actionText() const
{
    if (installed()) {
        return i18nc("@action:button %1 is a program", "Open %1", m_row.name);
    }
    switch (m_row.lane) {
    case ProgramRow::Port:
    case ProgramRow::Box:
        return i18nc("@action:button %1 is a program", "Find %1 in Discover", m_row.name);
    case ProgramRow::Web:
        return i18nc("@action:button %1 is a web site", "Add %1 as a Web App", m_row.name);
    case ProgramRow::None:
        return {};
    case ProgramRow::Unknown:
        break;
    }
    return i18nc("@action:button", "Open Discover");
}

QString Advisor::actionIcon() const
{
    if (installed()) {
        return u"system-run"_s;
    }
    return m_row.lane == ProgramRow::Web ? u"applications-internet"_s : u"plasmadiscover"_s;
}

bool Advisor::wine() const
{
    return !QStandardPaths::findExecutable(u"wine"_s).isEmpty();
}

QString Advisor::problem() const
{
    return m_problem;
}

QStringList Advisor::command() const
{
    if (installed()) {
        return {};
    }
    switch (m_row.lane) {
    case ProgramRow::Port:
    case ProgramRow::Box:
        return {u"plasma-discover"_s, u"--search"_s, m_row.name};
    case ProgramRow::Web:
        return {u"kdos-webapps"_s, u"--add"_s, m_row.target};
    case ProgramRow::None:
        return {};
    case ProgramRow::Unknown:
        break;
    }
    return {u"plasma-discover"_s};
}

void Advisor::act()
{
    if (installed()) {
        auto *job = new KIO::ApplicationLauncherJob(KService::serviceByStorageId(m_row.entry), this);
        connect(job, &KJob::result, this, [this](KJob *j) {
            if (j->error()) {
                m_problem = j->errorString();
                Q_EMIT problemChanged();
            } else {
                Q_EMIT finished();
            }
        });
        job->start();
        return;
    }
    run(command());
}

void Advisor::useWine()
{
    if (wine()) {
        run({u"wine"_s, u"start"_s, u"/unix"_s, m_path});
    } else {
        run({u"plasma-discover"_s, u"--search"_s, u"wine"_s});
    }
}

void Advisor::run(const QStringList &c)
{
    if (c.isEmpty()) {
        return;
    }
    if (QProcess::startDetached(c.first(), c.mid(1))) {
        Q_EMIT finished();
        return;
    }
    m_problem = i18nc("@info %1 is a program", "%1 could not be started.", c.first());
    Q_EMIT problemChanged();
}

}
