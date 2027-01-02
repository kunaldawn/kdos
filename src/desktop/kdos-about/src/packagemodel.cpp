/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   packagemodel — see packagemodel.h
 */

#include "packagemodel.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Kdos
{

QList<Package> parsePackages(const QByteArray &json)
{
    QList<Package> out;
    const QJsonArray a = QJsonDocument::fromJson(json).object()["packages"_L1].toArray();
    out.reserve(a.size());
    for (const QJsonValue &v : a) {
        const QJsonObject o = v.toObject();
        const QString name = o["name"_L1].toString();
        if (!name.isEmpty()) {
            out << Package{name, name, o["version"_L1].toString(), o["license"_L1].toString(), o["homepage"_L1].toString()};
        }
    }
    return out;
}

PackageModel::PackageModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

void PackageModel::setPackages(const QList<Package> &packages)
{
    m_all = packages;
    filter();
}

void PackageModel::setSearch(const QString &text)
{
    if (text.trimmed() == m_search) {
        return;
    }
    m_search = text.trimmed();
    filter();
    Q_EMIT searchChanged();
}

void PackageModel::filter()
{
    const QStringList words = m_search.split(u' ', Qt::SkipEmptyParts);
    beginResetModel();
    m_shown.clear();
    for (int i = 0; i < m_all.size(); i++) {
        const Package &p = m_all[i];
        const bool all = std::ranges::all_of(words, [&p](const QString &w) {
            return p.title.contains(w, Qt::CaseInsensitive) || p.license.contains(w, Qt::CaseInsensitive);
        });
        if (all) {
            m_shown << i;
        }
    }
    endResetModel();
    Q_EMIT countChanged();
}

int PackageModel::count() const
{
    return int(m_shown.size());
}

QString PackageModel::search() const
{
    return m_search;
}

int PackageModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant PackageModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const Package &p = m_all[m_shown[index.row()]];
    switch (role) {
    case Qt::DisplayRole:
    case TitleRole:
        return p.title;
    case NameRole:
        return p.name;
    case VersionRole:
        return p.version;
    case LicenseRole:
        return p.license;
    case HomepageRole:
        return p.homepage;
    }
    return {};
}

QHash<int, QByteArray> PackageModel::roleNames() const
{
    return {{TitleRole, "title"}, {NameRole, "name"}, {VersionRole, "version"}, {LicenseRole, "license"}, {HomepageRole, "homepage"}};
}

}
