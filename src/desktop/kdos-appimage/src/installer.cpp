/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   installer — one AppImage, and what the person decides about it
 */

#include "installer.h"

#include <KFormat>
#include <KIO/ApplicationLauncherJob>
#include <KLocalizedString>
#include <KService>

#include <QFileInfo>
#include <QIcon>
#include <QStandardPaths>
#include <QTextDocument>

using namespace Qt::StringLiterals;

namespace Kdos
{

Installer::Installer(QObject *parent)
    : QObject(parent)
{
    connect(&m_infoProcess, &QProcess::finished, this, [this] {
        m_info = parseInfo(m_infoProcess.readAllStandardOutput());
        m_problem = m_info.error;
        setState(m_info.error.isEmpty() ? Asking : Refused);
    });
    connect(&m_infoProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            m_problem = i18nc("@info", "kdos-appbox, which reads AppImages, is not installed.");
            setState(Refused);
        }
    });
    connect(&m_iconProcess, &QProcess::finished, this, [this](int code) {
        if (code == 0) {
            m_icon = decodeIcon(m_iconProcess.readAllStandardOutput(), 256);
            Q_EMIT iconChanged();
        }
    });
    m_work.setProcessChannelMode(QProcess::MergedChannels);
    /* A tried application inherits it, and one that reads a pipe nobody
     * writes to waits for ever with no window. */
    m_work.setStandardInputFile(QProcess::nullDevice());
    connect(&m_work, &QProcess::readyReadStandardOutput, this, &Installer::readWork);
    connect(&m_work, &QProcess::finished, this, &Installer::workFinished);
    connect(&m_work, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            workFinished(-1, QProcess::CrashExit);
        }
    });
}

Installer::~Installer()
{
    /* A process's signals reach a half-destroyed object otherwise. */
    m_infoProcess.disconnect(this);
    m_iconProcess.disconnect(this);
    m_work.disconnect(this);
}

void Installer::setFile(const QString &path)
{
    m_path = QFileInfo(path).absoluteFilePath();
    Q_EMIT changed();
    m_infoProcess.setStandardErrorFile(QProcess::nullDevice());
    m_infoProcess.start(appboxProgram(), {u"appimage"_s, u"info"_s, m_path});
    m_iconProcess.setStandardErrorFile(QProcess::nullDevice());
    m_iconProcess.start(appboxProgram(), {u"appimage"_s, u"icon"_s, m_path});
}

void Installer::setState(State state)
{
    m_state = state;
    Q_EMIT changed();
}

Installer::State Installer::state() const
{
    return m_state;
}

QString Installer::fileName() const
{
    return QFileInfo(m_path).fileName();
}

QString Installer::name() const
{
    return m_info.name.isEmpty() ? fileName() : m_info.name;
}

QString Installer::comment() const
{
    return m_info.comment;
}

QString Installer::version() const
{
    return m_info.version;
}

QString Installer::size() const
{
    return KFormat().formatByteSize(double(m_info.bytes));
}

QString Installer::sha256() const
{
    return m_info.sha256;
}

QVariant Installer::icon() const
{
    if (m_icon.isNull()) {
        return u"application-x-executable"_s;
    }
    return QIcon(QPixmap::fromImage(m_icon));
}

QString Installer::notes() const
{
    QStringList lines;
    if (m_state != Asking) {
        return {};
    }
    if (m_info.same) {
        lines << i18nc("@info", "This very file is already installed.");
    } else if (m_info.installed && !m_info.installedVersion.isEmpty()) {
        lines << i18nc("@info %1 is a version number", "It replaces the installed version %1. Its settings and files stay.", m_info.installedVersion);
    } else if (m_info.installed) {
        lines << i18nc("@info", "It replaces the one installed now. Its settings and files stay.");
    } else if (m_info.files) {
        lines << i18nc("@info", "The settings and files of an earlier copy are still here, and this one uses them.");
    }
    if (!m_info.inside) {
        lines << i18nc("@info", "Its name and picture can be read only while it is installed, so the name here is the file's.");
    }
    if (!m_info.runtime && !m_info.online) {
        lines << i18nc("@info", "The first AppImage needs parts that all of them share, and this computer is not online. Connect, then open the file again.");
    } else if (!m_info.runtime) {
        lines << i18nc("@info", "The first AppImage also downloads the parts that all of them share, which takes some minutes.");
    }
    return lines.join(u'\n');
}

QString Installer::problem() const
{
    return m_problem;
}

/* A message bar guesses its text's format, and a reason quotes names out of
 * the file: one holding a tag would be drawn as HTML and its pictures
 * fetched. */
QString Installer::problemHtml() const
{
    // Plain wherever the message would not take it for markup: the text is also
    // the message's accessible name, and a screen reader reads the tags.
    return Qt::mightBeRichText(m_problem) ? Qt::convertFromPlainText(m_problem) : m_problem;
}

QString Installer::progress() const
{
    return m_progress;
}

bool Installer::installed() const
{
    return m_info.installed;
}

bool Installer::same() const
{
    return m_info.same;
}

bool Installer::canBuild() const
{
    return m_info.runtime || m_info.online;
}

bool Installer::useFiles() const
{
    return m_useFiles;
}

void Installer::setUseFiles(bool on)
{
    if (m_useFiles != on) {
        m_useFiles = on;
        Q_EMIT useFilesChanged();
    }
}

qint64 Installer::unread() const
{
    return m_work.bytesAvailable();
}

QStringList Installer::installArguments() const
{
    QStringList args{u"install"_s, u"--sha256="_s + m_info.sha256};
    /* A box that stands keeps the access it was given; the Boxes settings
     * page is where that changes. */
    if (!m_info.installed) {
        args << (m_useFiles ? u"--home=shared"_s : u"--home=private"_s);
    }
    return args << u"appimage:"_s + m_path;
}

QStringList Installer::tryArguments() const
{
    return {u"throwaway"_s, u"--sha256="_s + m_info.sha256, m_path};
}

void Installer::install()
{
    if (m_state == Asking && canBuild() && !m_info.same) {
        startWork(Installing, installArguments());
    }
}

void Installer::tryOnce()
{
    if (m_state == Asking && canBuild()) {
        startWork(Trying, tryArguments());
    }
}

void Installer::startWork(State state, const QStringList &arguments)
{
    m_problem.clear();
    m_progress.clear();
    m_lastLine.clear();
    Q_EMIT progressChanged();
    setState(state);
    m_work.start(appboxProgram(), arguments);
}

/* kdos-appbox prints a line per step: `==> building kdos/rt-appimage`, and
 * `==> opening <name>` when a throwaway's window is next. */
void Installer::readWork()
{
    while (m_state != Running && m_work.canReadLine()) {
        const QString line = QString::fromUtf8(m_work.readLine()).trimmed();
        if (line.isEmpty()) {
            continue;
        }
        m_lastLine = line;
        if (line.startsWith("==> building kdos/appimage."_L1)) {
            m_progress = i18nc("@info:progress", "Unpacking it into its box…");
        } else if (line.startsWith("==> building "_L1)) {
            m_progress = i18nc("@info:progress", "Making the parts that AppImages share. This happens once.");
        } else if (m_state == Trying && line.startsWith("==> opening "_L1)) {
            setState(Running);
        }
        Q_EMIT progressChanged();
    }
    /* From here on it is the application that prints, as much as it likes and
     * with no line ends if it likes. */
    if (m_state == Running) {
        m_work.readAll();
    }
}

void Installer::workFinished(int code, QProcess::ExitStatus status)
{
    readWork();
    if (m_state == Running) {
        /* The box has closed; a start that failed is kdos-appbox's own
         * notification. */
        Q_EMIT finished();
        return;
    }
    if (status == QProcess::NormalExit && code == 0) {
        if (m_state == Installing) {
            m_info.installed = true;
            m_info.same = true;
            setState(Installed);
        } else {
            Q_EMIT finished();
        }
        return;
    }
    const QString rest = QString::fromUtf8(m_work.readAll()).trimmed();
    if (!rest.isEmpty()) {
        m_lastLine = rest;
    }
    m_lastLine.remove("kdos-appbox: "_L1);
    m_problem = m_state == Trying ? i18nc("@info %1 is a reason", "It could not be run. %1", m_lastLine)
                                  : i18nc("@info %1 is a reason", "It was not installed. %1", m_lastLine);
    setState(Asking);
}

void Installer::open()
{
    /* By path: the entry is newer than the service cache. */
    const QString entry = QStandardPaths::locate(QStandardPaths::ApplicationsLocation, m_info.box + u".desktop"_s);
    if (entry.isEmpty()) {
        m_problem = i18nc("@info", "It is installed, and it has no menu entry that could start it.");
        Q_EMIT changed();
        return;
    }
    auto *job = new KIO::ApplicationLauncherJob(KService::Ptr(new KService(entry)));
    connect(job, &KJob::result, this, [this, job] {
        if (job->error()) {
            m_problem = job->errorString();
            Q_EMIT changed();
        } else {
            Q_EMIT finished();
        }
    });
    job->start();
}

}

#include "moc_installer.cpp"
