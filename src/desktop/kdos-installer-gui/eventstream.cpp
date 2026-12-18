/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   eventstream — `kinstall --events json`, read into the Install page
 */

#include "eventstream.h"

#include <KLocalizedString>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace Kdos
{

EventStream::EventStream(QObject *parent)
    : QAbstractListModel(parent)
    , m_log(new LogModel(this))
{
}

int EventStream::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_steps.size());
}

QVariant EventStream::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const Step &s = m_steps.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case TitleRole:
        return s.title;
    case DetailRole:
        return s.detail;
    case StateRole:
        return s.state;
    case FracRole:
        return s.frac;
    case NoteRole:
        return s.note;
    default:
        return {};
    }
}

QHash<int, QByteArray> EventStream::roleNames() const
{
    return {
        {TitleRole, "title"},
        {DetailRole, "detail"},
        {StateRole, "stepState"},
        {FracRole, "frac"},
        {NoteRole, "note"},
    };
}

void EventStream::reset()
{
    beginResetModel();
    m_steps.clear();
    endResetModel();
    m_pending.clear();
    m_current = -1;
    m_note.clear();
    m_warnings.clear();
    m_log->clear();
    m_failure.clear();
    m_status = -1;
    m_started = false;
    Q_EMIT progressChanged();
    Q_EMIT warningsChanged();
    Q_EMIT statusChanged();
}

QString EventStream::currentTitle() const
{
    return m_current >= 0 && m_current < m_steps.size() ? m_steps.at(m_current).title : QString();
}

double EventStream::overall() const
{
    double counted = 0;
    double done = 0;
    for (const Step &s : m_steps) {
        if (s.state == QLatin1String("skipped")) {
            continue;
        }
        counted += s.weight;
        if (s.state == QLatin1String("done")) {
            done += s.weight;
        } else if (s.state == QLatin1String("running") && s.frac > 0) {
            done += s.weight * qMin(s.frac, 1.0);
        }
    }
    return counted > 0 ? done / counted : 0;
}

void EventStream::touch(int step)
{
    if (step >= 0 && step < m_steps.size()) {
        const QModelIndex i = index(step);
        Q_EMIT dataChanged(i, i);
    }
}

void EventStream::setState(int step, const QString &state)
{
    if (step < 0 || step >= m_steps.size()) {
        return;
    }
    m_steps[step].state = state;
    touch(step);
}

bool EventStream::feed(const QByteArray &bytes)
{
    bool ok = true;
    m_pending += bytes;
    for (;;) {
        const qsizetype nl = m_pending.indexOf('\n');
        if (nl < 0) {
            break;
        }
        const QByteArray l = m_pending.left(nl).trimmed();
        m_pending.remove(0, nl + 1);
        if (!l.isEmpty() && !line(l)) {
            ok = false;
        }
    }
    return ok;
}

/*
 * ONE EVENT. A step begun closes every earlier running step, as the terminal
 * wizard's table does: a skipped step often sits between two, and "the one
 * before" would leave the real predecessor spinning. The console is told of
 * every event but the plan, a progress fraction and the end: a step by the
 * plan's title for it, a warning the first time it comes (a retried step
 * sends its warning again), and the failure once, whichever of the F line, the
 * exit line or the pipe's close names it first.
 */
bool EventStream::line(const QByteArray &l)
{
    QJsonParseError err;
    const QJsonObject o = QJsonDocument::fromJson(l, &err).object();
    if (err.error != QJsonParseError::NoError || !o.contains(QStringLiteral("t"))) {
        return false;
    }
    const QString t = o.value(QStringLiteral("t")).toString();
    const int step = o.value(QStringLiteral("step")).toInt(-1);
    m_started = true;

    if (t == QLatin1String("plan")) {
        beginResetModel();
        m_steps.clear();
        const QJsonArray steps = o.value(QStringLiteral("steps")).toArray();
        for (const QJsonValue &v : steps) {
            const QJsonObject s = v.toObject();
            /* A weight that is missing, or not a positive number, is 1. */
            const double weight = s.value(QStringLiteral("weight")).toDouble(1);
            m_steps.append({s.value(QStringLiteral("title")).toString(),
                            s.value(QStringLiteral("detail")).toString(),
                            s.value(QStringLiteral("state")).toString(),
                            -1,
                            QString(),
                            weight > 0 ? weight : 1});
        }
        endResetModel();
    } else if (t == QLatin1String("S")) {
        for (int k = 0; k < step && k < m_steps.size(); k++) {
            if (m_steps.at(k).state == QLatin1String("running")) {
                setState(k, QStringLiteral("done"));
            }
        }
        m_current = step;
        m_note.clear();
        if (step >= 0 && step < m_steps.size()) {
            m_steps[step].frac = -1;
        }
        setState(step, QStringLiteral("running"));
        m_log->stepBegun(currentTitle().isEmpty() ? o.value(QStringLiteral("title")).toString() : currentTitle());
    } else if (t == QLatin1String("K")) {
        setState(step, QStringLiteral("skipped"));
        if (step >= 0 && step < m_steps.size()) {
            m_log->stepSkipped(m_steps.at(step).title);
        }
    } else if (t == QLatin1String("P")) {
        if (step >= 0 && step < m_steps.size()) {
            m_steps[step].frac = o.value(QStringLiteral("frac")).toDouble(-1);
            touch(step);
        }
    } else if (t == QLatin1String("N")) {
        m_note = o.value(QStringLiteral("text")).toString();
        m_log->note(m_note);
        if (step >= 0 && step < m_steps.size()) {
            m_steps[step].note = m_note;
            touch(step);
        }
    } else if (t == QLatin1String("L")) {
        m_log->logLine(o.value(QStringLiteral("text")).toString());
        return true;
    } else if (t == QLatin1String("W")) {
        const QString w = o.value(QStringLiteral("text")).toString();
        if (!m_warnings.contains(w)) {
            m_log->warning(w);
            m_warnings.append(w);
            Q_EMIT warningsChanged();
        }
        return true;
    } else if (t == QLatin1String("F")) {
        m_failure = o.value(QStringLiteral("text")).toString();
        m_log->failure(m_failure);
        setState(step, QStringLiteral("failed"));
    } else if (t == QLatin1String("D")) {
        for (int k = 0; k < m_steps.size(); k++) {
            if (m_steps.at(k).state == QLatin1String("running")) {
                setState(k, QStringLiteral("done"));
            }
        }
    } else if (t == QLatin1String("exit")) {
        m_status = o.value(QStringLiteral("status")).toInt(1);
        if (m_status != 0 && m_failure.isEmpty()) {
            m_failure = i18n("The install stopped without saying why.");
            m_log->failure(m_failure);
        }
        Q_EMIT progressChanged();
        Q_EMIT statusChanged();
        Q_EMIT finished();
        return true;
    } else {
        return false;
    }
    Q_EMIT progressChanged();
    return true;
}

/*
 * THE PIPE CLOSED. With an exit line already read this is the expected end.
 * Without one the backend never finished, and the page must say so rather
 * than wait for ever. Before any event, the end is pkexec's: 126 when the
 * authentication dialog was dismissed and 127 when polkit did not authorise
 * (the KDE agent's Cancel is that), both a refusal of permission; Backend
 * checks that kinstall exists before pkexec is started, so 127 never means
 * a missing binary. After an event, kinstall itself died.
 */
void EventStream::close(int exitCode)
{
    if (!m_pending.trimmed().isEmpty()) {
        line(m_pending.trimmed());
        m_pending.clear();
    }
    if (m_status >= 0) {
        return;
    }
    m_status = exitCode ? exitCode : 1;
    if (m_failure.isEmpty()) {
        if (!m_started && (exitCode == 126 || exitCode == 127)) {
            m_failure = i18n("Permission to install was not given.");
        } else {
            m_failure = i18n("The installer's backend stopped unexpectedly (status %1).", exitCode);
        }
        m_log->failure(m_failure);
    }
    if (m_current >= 0) {
        setState(m_current, QStringLiteral("failed"));
    }
    Q_EMIT progressChanged();
    Q_EMIT statusChanged();
    Q_EMIT finished();
}

void EventStream::fail(const QString &text)
{
    if (m_status >= 0) {
        return;
    }
    m_status = 1;
    m_failure = text;
    m_log->failure(m_failure);
    Q_EMIT progressChanged();
    Q_EMIT statusChanged();
    Q_EMIT finished();
}

}
