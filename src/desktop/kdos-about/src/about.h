/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   about — what the About KDOS window shows
 *
 * The release comes from `kdos version --json` and nowhere else, so the window
 * and the command cannot name one system two ways. The licences come from
 * `kpkg list --json --long` and the texts under /usr/share/licenses, the
 * credits from /usr/share/kdos/credits.tsv. A value that is not known has no
 * row.
 */

#pragma once

#include "packagemodel.h"

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QQmlEngine>
#include <QStringList>
#include <QVariantList>

#include <functional>

namespace Kdos
{

/* One line of the overview: `label` and `value` in the person's language,
 * `english` the line Copy Details writes. */
struct Fact {
    QString label;
    QString value;
    QString english;
};

struct Credit {
    QString section;
    QString name;
    QString part; // what of it is in KDOS
    QString url;
};

/* `system` is the object `kdos version --json` prints. */
QList<Fact> facts(const QJsonObject &system);
/* The block Copy Details puts on the clipboard: English, whatever the
 * language of the window, because a bug report is read by someone else. */
QString detailsText(const QJsonObject &system);

QList<Credit> parseCredits(const QByteArray &tsv);

/* The names of the licence texts of `package`, relative to its directory
 * under `root`, and one of them. Nothing outside `root` is listed or read,
 * whatever a name or a link says. */
QStringList licenceFiles(const QString &root, const QString &package);
QString licenceText(const QString &root, const QString &package, const QString &file);

class About : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString title READ title NOTIFY systemChanged)
    Q_PROPERTY(QVariantList facts READ factList NOTIFY systemChanged)
    Q_PROPERTY(QVariantList links READ links NOTIFY systemChanged)
    Q_PROPERTY(bool loaded READ loaded NOTIFY systemChanged)
    Q_PROPERTY(Kdos::PackageModel *packages READ packages CONSTANT)
    Q_PROPERTY(bool listing READ listing NOTIFY listingChanged)
    Q_PROPERTY(QVariantList credits READ credits CONSTANT)
    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)

public:
    explicit About(QObject *parent = nullptr);

    /* What to run and read in place of the installed ones, for the tests. */
    void setCommands(const QStringList &version, const QStringList &packages);
    void setPaths(const QString &licences, const QString &credits);

    [[nodiscard]] QString title() const;
    [[nodiscard]] QVariantList factList() const;
    [[nodiscard]] QVariantList links() const;
    [[nodiscard]] bool loaded() const;
    [[nodiscard]] PackageModel *packages();
    [[nodiscard]] bool listing() const;
    [[nodiscard]] QVariantList credits() const;
    [[nodiscard]] QString problem() const;

    /* The pages the window has, by the names `--page` takes. */
    static QStringList pages();

    Q_INVOKABLE QStringList licenceFiles(const QString &package) const;
    Q_INVOKABLE QString licenceText(const QString &package, const QString &file) const;

public Q_SLOTS:
    void load();
    /* The package list, read once, when its page is first shown. */
    void loadPackages();
    void copyDetails();
    /* One of the pages this window points at: system, health, versions,
     * notes or book. Any other word opens nothing. */
    void open(const QString &what);
    /* A web address, http or https only: an address comes from a recipe. */
    void openLink(const QString &url);
    void clearProblem();

Q_SIGNALS:
    void systemChanged();
    void listingChanged();
    void problemChanged();
    void copied();
    /* A second start of the program asked for `page`. */
    void pageRequested(const QString &page);

private:
    using Done = std::function<void(bool ok, const QByteArray &out, const QString &err)>;
    void run(const QStringList &command, const Done &done);
    void setProblem(const QString &text);

    QStringList m_versionCommand;
    QStringList m_packagesCommand;
    QString m_licences;
    QString m_credits;
    QJsonObject m_system;
    PackageModel m_packages;
    QString m_problem;
    bool m_loaded = false;
    bool m_listing = false;
    bool m_listed = false;
};

}
