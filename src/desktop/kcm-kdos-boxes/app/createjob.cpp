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

#include "createjob.h"

#include <KLocalizedString>

#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QStandardPaths>

#include <csignal>
#include <sys/prctl.h>
#include <utility>

using namespace Qt::StringLiterals;

namespace Kdos
{

namespace
{
/* The order the stages come in, whichever of them a box has. */
const QStringList Order{u"pull"_s, u"create"_s, u"copy"_s, u"setup"_s};

/* kdos-box gives podman ten seconds and then ends it, and takes the box away
 * after that. */
constexpr int CancelGraceMs = 60 * 1000;
constexpr int LogLines = 2000;

QString stageText(const QString &stage)
{
    if (stage == "pull"_L1) {
        return i18nc("@item a step of making a box", "Download the software");
    }
    if (stage == "create"_L1) {
        return i18nc("@item a step of making a box", "Create the box");
    }
    if (stage == "copy"_L1) {
        return i18nc("@item a step of making a box", "Copy what was written in the other box");
    }
    return i18nc("@item a step of making a box", "Set the box up");
}
}

CreateJob::CreateJob(QObject *parent)
    : QObject(parent)
{
}

CreateJob::~CreateJob()
{
    if (m_process && m_process->state() != QProcess::NotRunning) {
        disconnect(m_process, nullptr, this, nullptr);
        m_process->terminate();
        m_process->waitForFinished(CancelGraceMs);
    }
}

void CreateJob::start(const QString &box, const QStringList &args, const QStringList &stages)
{
    if (isActive()) {
        return;
    }
    m_box = box;
    m_planned = stages;
    m_made = false;
    m_log.clear();
    run(args);
}

void CreateJob::resume()
{
    if (isActive() || m_box.isEmpty()) {
        return;
    }
    m_planned = {u"setup"_s};
    run({u"start"_s, m_box, u"--wait"_s, u"--progress=json"_s});
}

void CreateJob::run(const QStringList &args)
{
    m_stage.clear();
    m_step.clear();
    m_layer = 0;
    m_partial.clear();
    m_logPartial.clear();
    m_problem = {};
    m_detail.clear();
    m_failed = m_finished = m_kept = false;
    Q_EMIT logChanged();

    const QString exe = QStandardPaths::findExecutable(u"kdos-box"_s);
    if (exe.isEmpty()) {
        fail(u"failed"_s, i18nc("@info %1 program name", "%1 is not installed.", u"kdos-box"_s), m_made);
        setState(Failed);
        Q_EMIT progressChanged();
        Q_EMIT finished(false);
        return;
    }
    m_process = new QProcess(this);
    m_process->setProgram(exe);
    m_process->setArguments(args);
    m_process->setStandardInputFile(QProcess::nullDevice());
    /* A window that is killed, or a session that ends, must not leave a
     * download nobody can see or stop. */
    m_process->setChildProcessModifier([] {
        ::prctl(PR_SET_PDEATHSIG, SIGTERM);
    });
    connect(m_process, &QProcess::readyReadStandardOutput, this, [this] {
        m_partial += m_process->readAllStandardOutput();
        for (qsizetype nl; (nl = m_partial.indexOf('\n')) >= 0;) {
            const QByteArray line = m_partial.left(nl);
            m_partial.remove(0, nl + 1);
            takeLine(line);
        }
    });
    connect(m_process, &QProcess::readyReadStandardError, this, [this] {
        appendLog(m_process->readAllStandardError());
    });
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            ended(-1, true);
        }
    });
    connect(m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        ended(code, status != QProcess::NormalExit);
    });
    setState(Running);
    Q_EMIT progressChanged();
    m_process->start();
}

void CreateJob::cancel()
{
    if (m_state != Running || !m_process) {
        return;
    }
    setState(Cancelling);
    Q_EMIT progressChanged();
    m_process->terminate();
}

void CreateJob::reset()
{
    if (isActive() || m_state == Idle) {
        return;
    }
    m_box.clear();
    m_planned.clear();
    m_stage.clear();
    m_problem = {};
    m_detail.clear();
    m_log.clear();
    m_made = m_kept = m_failed = m_finished = false;
    setState(Idle);
    Q_EMIT progressChanged();
    Q_EMIT logChanged();
}

void CreateJob::takeLine(const QByteArray &line)
{
    const QJsonObject o = QJsonDocument::fromJson(line).object();
    if (o.isEmpty()) {
        return;
    }
    if (o.contains("error"_L1)) {
        fail(o.value("error"_L1).toString(), o.value("text"_L1).toString(), o.value("kept"_L1).toBool());
        return;
    }
    const QString stage = o.value("stage"_L1).toString();
    if (stage == "created"_L1) {
        m_made = true;
    } else if (stage == "ready"_L1) {
        m_finished = true;
    } else if (Order.contains(stage)) {
        enter(stage);
        if (const int layer = o.value("layer"_L1).toInt(); layer > m_layer) {
            m_layer = layer;
        }
        if (const QString step = o.value("step"_L1).toString(); !step.isEmpty()) {
            m_step = step;
        }
    } else {
        return;
    }
    Q_EMIT progressChanged();
}

void CreateJob::enter(const QString &stage)
{
    if (stage == m_stage) {
        return;
    }
    m_stage = stage;
    m_step.clear();
    if (!m_planned.contains(stage)) {
        qsizetype at = 0;
        while (at < m_planned.size() && Order.indexOf(m_planned.at(at)) < Order.indexOf(stage)) {
            ++at;
        }
        m_planned.insert(at, stage);
    }
}

void CreateJob::fail(const QString &code, const QString &text, bool kept)
{
    m_failed = true;
    m_kept = kept;
    m_problem = problemFor(code, m_box, kept);
    if (kept && m_stage == "copy"_L1) {
        /* Going on with its setup would hand over a clone that lacks what
         * it was made to hold. */
        m_problem = {code,
                     i18nc("@title", "The copy did not finish"),
                     i18nc("@info %1 box", "%1 was made without what was written in the other box. Remove it, then make it again.", m_box),
                     QString(),
                     i18nc("@action:button", "Close")};
    }
    m_detail = text;
}

void CreateJob::ended(int exitCode, bool crashed)
{
    if (!m_process) {
        return;
    }
    if (!m_partial.isEmpty()) {
        takeLine(std::exchange(m_partial, {}));
    }
    appendLog(m_process->readAllStandardError() + '\n');
    const QString why = m_process->errorString();
    m_process->deleteLater();
    m_process = nullptr;

    const bool ok = !m_failed && !crashed && exitCode == 0 && m_finished;
    if (!ok && !m_failed) {
        /* It ended without its last line. An import says what is wrong with
         * the file, or that kdos-packd does not answer, on stderr before the
         * first stage. */
        QString last;
        for (auto it = m_log.crbegin(); it != m_log.crend() && last.isEmpty(); ++it) {
            last = it->trimmed();
        }
        fail(m_state == Cancelling ? u"cancelled"_s : last.contains("kdos-packd"_L1) ? u"packd"_s : u"failed"_s, last.isEmpty() ? why : last, m_made);
    }
    setState(ok ? Succeeded : Failed);
    Q_EMIT progressChanged();
    Q_EMIT logChanged();
    Q_EMIT finished(ok);
}

void CreateJob::appendLog(const QByteArray &text)
{
    m_logPartial += text;
    bool added = false;
    for (qsizetype nl; (nl = m_logPartial.indexOf('\n')) >= 0;) {
        /* A progress line rewritten in place is its last writing. */
        const QString line = QString::fromUtf8(m_logPartial.left(nl)).section(u'\r', -1);
        m_logPartial.remove(0, nl + 1);
        if (!line.trimmed().isEmpty()) {
            m_log << line;
            added = true;
        }
    }
    if (m_log.size() > LogLines) {
        m_log.remove(0, m_log.size() - LogLines);
    }
    if (added) {
        Q_EMIT logChanged();
    }
}

void CreateJob::setState(State state)
{
    m_state = state;
    Q_EMIT stateChanged();
}

CreateJob::State CreateJob::state() const
{
    return m_state;
}

bool CreateJob::isActive() const
{
    return m_state == Running || m_state == Cancelling;
}

QString CreateJob::box() const
{
    return m_box;
}

QVariantList CreateJob::stages() const
{
    const qsizetype at = m_state == Succeeded ? m_planned.size() : m_planned.indexOf(m_stage);
    QVariantList out;
    for (qsizetype i = 0; i < m_planned.size(); ++i) {
        out << QVariantMap{{u"text"_s, stageText(m_planned.at(i))}, {u"state"_s, i < at ? u"done"_s : i == at ? u"current"_s : u"waiting"_s}};
    }
    return out;
}

QString CreateJob::headline() const
{
    if (m_state == Cancelling) {
        return i18nc("@info:progress", "Cancelling, and taking away what was made…");
    }
    if (m_state != Running) {
        return QString();
    }
    if (m_stage == "pull"_L1) {
        return i18nc("@info:progress", "Downloading the software…");
    }
    if (m_stage == "create"_L1) {
        return i18nc("@info:progress", "Creating the box…");
    }
    if (m_stage == "copy"_L1) {
        return i18nc("@info:progress", "Copying what was written in the other box…");
    }
    if (m_stage == "setup"_L1) {
        return i18nc("@info:progress", "Setting the box up. The first time can take a few minutes…");
    }
    return i18nc("@info:progress", "Starting…");
}

QString CreateJob::detail() const
{
    if (m_state != Running) {
        return QString();
    }
    if (m_stage == "pull"_L1 && m_layer > 0) {
        return i18nc("@info:progress %1 a count; how many there are is not known", "Part %1 of the download has begun", m_layer);
    }
    return m_stage == "setup"_L1 ? m_step : QString();
}

QString CreateJob::log() const
{
    return m_log.join(u'\n');
}

QString CreateJob::errorCode() const
{
    return m_problem.code;
}

QString CreateJob::errorTitle() const
{
    return m_problem.title;
}

QString CreateJob::errorText() const
{
    return m_problem.text;
}

QString CreateJob::errorDetail() const
{
    return m_detail;
}

QString CreateJob::errorAction() const
{
    return m_problem.action;
}

QString CreateJob::errorActionText() const
{
    return m_problem.actionText;
}

bool CreateJob::leftBox() const
{
    return m_state == Failed && m_kept && m_problem.code != "exists"_L1;
}

QStringList CreateJob::knownCodes()
{
    return {u"name"_s,
            u"value"_s,
            u"base"_s,
            u"exists"_s,
            u"not-found"_s,
            u"store-image"_s,
            u"no-space"_s,
            u"offline"_s,
            u"packd"_s,
            u"live-session"_s,
            u"setup-timeout"_s,
            u"setup-failed"_s,
            u"cancelled"_s,
            u"failed"_s};
}

CreateProblem CreateJob::problemFor(const QString &code, const QString &box, bool kept)
{
    const auto problem = [&code](const QString &title, const QString &text, const QString &action, const QString &actionText) {
        return CreateProblem{code, title, text, action, actionText};
    };
    const QString name = i18nc("@action:button", "Choose Another Name");
    const QString source = i18nc("@action:button", "Choose Something Else");
    const QString retry = i18nc("@action:button", "Try Again");

    if (code == "name"_L1) {
        return problem(i18nc("@title", "That name cannot be used"),
                       i18nc("@info", "A box's name is 1 to 63 letters, digits, dots, dashes and underscores, and starts with a letter or a digit."),
                       u"name"_s,
                       name);
    }
    if (code == "exists"_L1) {
        return problem(i18nc("@title", "That name is taken"),
                       i18nc("@info %1 box", "There is a box named %1, or a removed box of that name left its data.", box),
                       u"name"_s,
                       name);
    }
    if (code == "value"_L1) {
        return problem(i18nc("@title", "A setting was refused"),
                       i18nc("@info", "One of the settings is not one a box can have."),
                       u"reach"_s,
                       i18nc("@action:button", "Change the Settings"));
    }
    if (code == "base"_L1) {
        return problem(i18nc("@title", "A box cannot be made from that"),
                       i18nc("@info", "What was chosen names no software a box can start from."),
                       u"source"_s,
                       source);
    }
    if (code == "not-found"_L1) {
        return problem(i18nc("@title", "The software was not found"),
                       i18nc("@info", "No image or pack of that name exists where it was looked for. Check its spelling and its version."),
                       u"source"_s,
                       source);
    }
    if (code == "store-image"_L1) {
        return problem(i18nc("@title", "The application is not installed"),
                       i18nc("@info", "This software belongs to an application that is no longer installed. Install it again in Discover, then make the box."),
                       u"store"_s,
                       i18nc("@action:button", "Open Discover"));
    }
    if (code == "no-space"_L1) {
        return problem(i18nc("@title", "There is not enough space"),
                       i18nc("@info", "The disk is full, or too full for this software once it is unpacked. Free some space, then try again."),
                       u"retry"_s,
                       retry);
    }
    if (code == "offline"_L1) {
        return problem(i18nc("@title", "The download could not be reached"),
                       i18nc("@info", "Check the network connection, then try again. What was downloaded already is kept."),
                       u"retry"_s,
                       retry);
    }
    if (code == "packd"_L1) {
        return problem(i18nc("@title", "The pack service did not answer"),
                       i18nc("@info", "kdos-packd opens packs, and it is not running. An administrator starts it with “service start packd”."),
                       u"retry"_s,
                       retry);
    }
    if (code == "live-session"_L1) {
        return problem(i18nc("@title", "This box needs an installed system"),
                       i18nc("@info", "This is a live session, which has nowhere to keep what the box would write. Install KDOS first."),
                       QString(),
                       i18nc("@action:button", "Close"));
    }
    if (code == "setup-timeout"_L1) {
        return problem(i18nc("@title", "Setting the box up took too long"),
                       i18nc("@info %1 box", "%1 is there, and its first setup did not finish. A slow network is the usual reason. Trying again goes on with it.", box),
                       u"resume"_s,
                       retry);
    }
    if (code == "setup-failed"_L1) {
        return problem(i18nc("@title", "The box could not be set up"),
                       i18nc("@info %1 box", "%1 is there, and its first setup failed. It installs a few packages, so it needs the network.", box),
                       u"resume"_s,
                       retry);
    }
    if (code == "cancelled"_L1) {
        return kept ? problem(i18nc("@title", "Cancelled"), i18nc("@info %1 box", "%1 is there, and its first setup did not finish.", box), u"resume"_s, retry)
                    : problem(i18nc("@title", "Cancelled"),
                              i18nc("@info", "No box was made. What was downloaded already is kept, and is not downloaded again."),
                              u"retry"_s,
                              retry);
    }
    return kept ? problem(i18nc("@title", "The box is not ready"), i18nc("@info %1 box", "%1 was made, and something after that failed.", box), u"resume"_s, retry)
                : problem(i18nc("@title", "The box was not made"), i18nc("@info", "Nothing was left behind."), u"retry"_s, retry);
}

}
