/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   logmodel — the install's console, one row per line
 */

#include "logmodel.h"

namespace Kdos
{

LogModel::LogModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int LogModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_lines.size() - m_first);
}

QVariant LogModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const Line &l = m_lines.at(m_first + index.row());
    switch (role) {
    case Qt::DisplayRole:
    case TextRole:
        return l.text;
    case KindRole:
        return l.kind;
    default:
        return {};
    }
}

QHash<int, QByteArray> LogModel::roleNames() const
{
    return {
        {TextRole, "line"},
        {KindRole, "kind"},
    };
}

/*
 * ONE LINE MORE. Past the cap the oldest row offered leaves the view before
 * the new one joins it, one row each way, and the line itself stays in
 * m_lines for all(): a view is never told of more than DisplayCap rows, and
 * nothing is copied to make room.
 */
void LogModel::add(const QString &kind, const QString &text)
{
    if (m_lines.size() - m_first >= DisplayCap) {
        beginRemoveRows(QModelIndex(), 0, 0);
        m_first++;
        endRemoveRows();
    }
    const int row = rowCount();
    beginInsertRows(QModelIndex(), row, row);
    m_lines.append({kind, text});
    endInsertRows();
    Q_EMIT countChanged();
}

void LogModel::logLine(const QString &text)
{
    add(text.startsWith(QLatin1String("$ ")) ? QStringLiteral("cmd") : QStringLiteral("out"), text);
}

void LogModel::note(const QString &text)
{
    if (!m_lines.isEmpty() && m_lines.constLast().kind == QLatin1String("out")) {
        QStringView said(m_lines.constLast().text);
        if (said.startsWith(QLatin1String("==> "))) {
            said = said.mid(4);
        }
        if (text == said || text.endsWith(QLatin1String(": ") + said)) {
            return;
        }
    }
    if (!m_lines.isEmpty() && m_lines.constLast().kind == QLatin1String("note")) {
        m_lines.last().text = text;
        const QModelIndex last = index(rowCount() - 1);
        Q_EMIT dataChanged(last, last, {TextRole, Qt::DisplayRole});
        return;
    }
    add(QStringLiteral("note"), text);
}

void LogModel::warning(const QString &text)
{
    add(QStringLiteral("warn"), QStringLiteral("warning: ") + text);
    Q_EMIT announce(QStringLiteral("warn"), text);
}

void LogModel::failure(const QString &text)
{
    add(QStringLiteral("fail"), QStringLiteral("failed: ") + text);
    Q_EMIT announce(QStringLiteral("fail"), text);
}

void LogModel::stepBegun(const QString &title)
{
    add(QStringLiteral("step"), QStringLiteral("==> ") + title);
    Q_EMIT announce(QStringLiteral("step"), title);
}

void LogModel::stepSkipped(const QString &title)
{
    add(QStringLiteral("step"), QStringLiteral("==> %1: skipped").arg(title));
}

void LogModel::clear()
{
    beginResetModel();
    m_lines.clear();
    m_first = 0;
    endResetModel();
    Q_EMIT countChanged();
}

QStringList LogModel::all() const
{
    QStringList out;
    out.reserve(m_lines.size());
    for (const Line &l : m_lines) {
        out.append(l.text);
    }
    return out;
}

}
