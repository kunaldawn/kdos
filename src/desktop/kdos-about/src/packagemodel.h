/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   packagemodel — the installed packages, each with its licence
 *
 * Read from `kpkg list --json --long`. The first row is KDOS itself, which is
 * no package. A search keeps the rows whose name and licence hold every word
 * of it.
 */

#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QString>
#include <qqmlregistration.h>

namespace Kdos
{

struct Package {
    QString title; // what the row shows
    QString name; // its directory of licence texts
    QString version;
    QString license; // the SPDX expression, or empty when not recorded
    QString homepage;
};

QList<Package> parsePackages(const QByteArray &json);

class PackageModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("About holds the one list")

    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY searchChanged)

public:
    enum Role { TitleRole = Qt::UserRole + 1, NameRole, VersionRole, LicenseRole, HomepageRole };

    explicit PackageModel(QObject *parent = nullptr);

    void setPackages(const QList<Package> &packages);

    [[nodiscard]] int count() const;
    [[nodiscard]] QString search() const;
    void setSearch(const QString &text);

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

Q_SIGNALS:
    void countChanged();
    void searchChanged();

private:
    void filter();

    QList<Package> m_all;
    QList<int> m_shown;
    QString m_search;
};

}
