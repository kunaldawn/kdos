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

#include "boxappsmodel.h"

#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Kdos
{

int BoxAppsModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_shown.size());
}

QVariant BoxAppsModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    const BoxApp &a = m_shown.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case NameRole:
        return a.name;
    case IdRole:
        return a.id;
    case CommentRole:
        return a.comment;
    case IconRole:
        return !a.icon.isEmpty() && !a.icon.contains(u'/') && QIcon::hasThemeIcon(a.icon) ? a.icon : u"application-x-executable"_s;
    case TerminalRole:
        return a.terminal;
    case InMenuRole:
        return a.exported || !a.launcher.isEmpty();
    case FixedRole:
        return !a.exported && !a.launcher.isEmpty();
    }
    return {};
}

QHash<int, QByteArray> BoxAppsModel::roleNames() const
{
    return {
        {IdRole, "appId"},
        {NameRole, "name"},
        {CommentRole, "comment"},
        {IconRole, "iconName"},
        {TerminalRole, "terminal"},
        {InMenuRole, "inMenu"},
        {FixedRole, "fixed"},
    };
}

QList<BoxApp> BoxAppsModel::parse(const QString &output, bool *ok)
{
    /* What the start of a stopped box says stands on lines of its own around
     * the document, which is one line. */
    QList<BoxApp> out;
    *ok = false;
    const auto lines = output.split(u'\n', Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const QJsonDocument doc = QJsonDocument::fromJson(line.toUtf8());
        if (!doc.isArray()) {
            continue;
        }
        *ok = true;
        const QJsonArray array = doc.array();
        for (const QJsonValue &v : array) {
            const QJsonObject o = v.toObject();
            BoxApp a;
            a.id = o.value("id"_L1).toString();
            a.name = o.value("name"_L1).toString().simplified();
            a.comment = o.value("comment"_L1).toString().simplified();
            a.icon = o.value("icon"_L1).toString();
            a.launcher = o.value("launcher"_L1).toString();
            a.terminal = o.value("terminal"_L1).toBool();
            a.noDisplay = o.value("nodisplay"_L1).toBool();
            a.exported = o.value("exported"_L1).toBool();
            if (!a.id.isEmpty()) {
                out << a;
            }
        }
        break;
    }
    return out;
}

void BoxAppsModel::setApps(const QList<BoxApp> &apps)
{
    m_all = apps;
    filter();
}

void BoxAppsModel::setExported(const QString &id, bool on)
{
    for (BoxApp &a : m_all) {
        if (a.id == id) {
            a.exported = on;
            if (!on) {
                a.launcher.clear();
            }
        }
    }
    filter();
}

void BoxAppsModel::filter()
{
    QList<BoxApp> shown;
    for (const BoxApp &a : std::as_const(m_all)) {
        /* One already in the menu is listed whatever it says of itself, or
         * there would be no switch to take it out with. */
        if (a.noDisplay && !a.exported && !m_showHidden) {
            continue;
        }
        if (!m_search.isEmpty() && !a.name.contains(m_search, Qt::CaseInsensitive) && !a.id.contains(m_search, Qt::CaseInsensitive)
            && !a.comment.contains(m_search, Qt::CaseInsensitive)) {
            continue;
        }
        shown << a;
    }
    /* The same applications: change the rows in place, so the switch a
     * person just pressed keeps the focus. */
    const bool same = std::equal(shown.cbegin(), shown.cend(), m_shown.cbegin(), m_shown.cend(), [](const BoxApp &a, const BoxApp &b) {
        return a.id == b.id;
    });
    if (same) {
        m_shown = shown;
        if (!m_shown.isEmpty()) {
            Q_EMIT dataChanged(index(0), index(int(m_shown.size()) - 1));
        }
    } else {
        beginResetModel();
        m_shown = shown;
        endResetModel();
    }
    Q_EMIT countChanged();
}

QString BoxAppsModel::search() const
{
    return m_search;
}

void BoxAppsModel::setSearch(const QString &text)
{
    const QString t = text.trimmed();
    if (t != m_search) {
        m_search = t;
        filter();
        Q_EMIT filterChanged();
    }
}

bool BoxAppsModel::showHidden() const
{
    return m_showHidden;
}

void BoxAppsModel::setShowHidden(bool show)
{
    if (show != m_showHidden) {
        m_showHidden = show;
        filter();
        Q_EMIT filterChanged();
    }
}

int BoxAppsModel::hiddenCount() const
{
    return int(std::count_if(m_all.cbegin(), m_all.cend(), [](const BoxApp &a) {
        return a.noDisplay && !a.exported;
    }));
}

}
