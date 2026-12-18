/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   apptreemodel — the Applications page's one tree of groups and programs
 *
 * Built from `kinstall --dump apps --json` and nothing else: two branches,
 * the native groups of /ports/groups with their member ports (a meta port
 * already expanded by kinstall into the ports it stands for) and the
 * catalogue's boxed groups with their apps. Every row is tri-state: a leaf
 * is ticked or not, and a group or branch is what its leaves are, partial
 * when they differ. A port in two groups is one program, ticked in both at
 * once. A port the live system holds (the dump's `present`) is installed
 * whatever is picked: it stays ticked, is never a pick, and adds nothing.
 *
 * NOTHING HERE RESOLVES A DEPENDENCY. A native row's size before any pick
 * is the apps dump's, from the release's index (a program's own package, a
 * group's the sum of its programs); the locks, the "needed by" names, the
 * "+N packages" counts and the sizes the dump did not give come from
 * `kinstall --dump resolve --json` (applyResolution), the release's own
 * solver. Without an index they are unknown, and an unknown size or count
 * is -1, never 0.
 */

#pragma once

#include <QAbstractItemModel>
#include <QHash>
#include <QJsonObject>
#include <QSet>
#include <QStringList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <memory>
#include <vector>

namespace Kdos
{

class AppTreeModel : public QAbstractItemModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("The application tree belongs to the Backend")

    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)

public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        DescriptionRole,
        /* Bytes the row adds on disk (qint64), -1 when not known: 0 for a
         * program the live system holds, which is installed anyway. */
        SizeRole,
        /* Qt::CheckState: a leaf ticked, locked or present is Checked. */
        CheckRole,
        /* Ticked because a ticked program needs it; it cannot be unticked
         * while one of NeededByRole is ticked. A group is never named for
         * its own member. */
        LockedRole,
        NeededByRole,
        /* What in the answers points at a language group, "the Japanese
         * keyboard", or "". */
        WhyRole,
        /* "branch" for the two top rows, else "native" or "boxed". */
        KindRole,
        /* The packages a ticked row brings beyond its own and the other
         * picks, from the last resolution; -1 when that does not say, 0
         * for a program the live system holds. */
        ExtraCountRole,
        /* The pick's id: a group id, a port name, or an app id (app.gimp). */
        IdRole,
        /* A boxed app's runtime (rt-gtk, rt-qt, …), information only. */
        RuntimeRole,
        /* A native program the live system already holds, and so the
         * installed one: ticked for good, never a pick. */
        PresentRole,
    };
    Q_ENUM(Roles)

    explicit AppTreeModel(QObject *parent = nullptr);
    ~AppTreeModel() override;

    /* The apps dump. A row seen before keeps its tick; a new one takes its
     * group's `chosen`, unless it is `present`. A native group whose `why`
     * is newly set is ticked whole, and one whose `why` went away is
     * unticked but for the ports another native group pointed at or ticked
     * whole holds; an untick of a group still pointed at stays, as in the
     * terminal wizard. A dump with the same rows as the last changes their
     * data and resets nothing. */
    void load(const QVariantMap &apps);
    /* The resolve dump for the current picks: its `packages` give each
     * native row its size, its locks and its "+N", its `boxed` each app's
     * runtime and size. */
    void applyResolution(const QJsonObject &resolution);

    /* A leaf flips; a group or branch ticks every leaf under it, or, when
     * all are ticked already, unticks them. A locked or present leaf
     * stays. */
    Q_INVOKABLE void toggle(const QModelIndex &index);
    /* Shows only the programs whose name, id or description holds `text`
     * (any case), with their group and branch around them; a group that
     * matches keeps all its programs. "" shows everything. */
    Q_INVOKABLE void setFilter(const QString &text);
    QString filter() const { return m_filter; }
    /* The picks as the answer file's keys: `groups` (native group ids),
     * `ports` and `apps` (boxed group ids and app ids). A group whose
     * leaves are all ticked is its id; otherwise its ticked leaves are
     * listed, each once, and none a full group already covers. A lock and
     * a present program are not picks, and a group made only of present
     * programs is none. */
    Q_INVOKABLE QVariantMap picks() const;

    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex &child) const override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

Q_SIGNALS:
    void picksChanged();
    void filterChanged();

private:
    struct Node;
    Node *node(const QModelIndex &index) const;
    QModelIndex indexOf(Node *n) const;
    void collectLeaves(const Node *n, std::vector<const Node *> &out) const;
    bool ticked(const Node *leaf) const;
    bool locked(const Node *leaf) const;
    QStringList lockers(const Node *leaf) const;
    const Node *nativeGroup(const QString &id) const;
    bool holds(const Node *group, const Node *leaf) const;
    bool active(const QString &name, const Node *group) const;
    /* Every leaf ticked or present, and one at least not present. */
    bool whole(const Node *group) const;
    Qt::CheckState state(const Node *n) const;
    qint64 size(const Node *n) const;
    int extraCount(const Node *n) const;
    bool namedGroupHolds(const Node *leaf) const;
    /* Ticks or unticks every leaf under `n` but a present one and those in
     * `keep`. */
    void setLeaves(Node *n, bool on, const QSet<QString> &keep);
    void refilter();
    void allChanged(Node *n);
    static bool sameRows(const Node *a, const Node *b);
    /* What a dump says of each row but its place: `to` and `from` have
     * the same rows. */
    static void takeData(Node *to, const Node *from);

    std::unique_ptr<Node> m_root;
    QString m_filter;
    /* The ticked leaves, by key: a port is ticked in every group it is in. */
    QSet<QString> m_ticked;
    /* Every leaf key a dump has listed, so a reload keeps the ticks. */
    QSet<QString> m_seen;
    /* The native groups a `why` pointed at in the last dump. */
    QSet<QString> m_suggested;
    /* From the last resolution, by package name. */
    QHash<QString, QStringList> m_neededBy;
    /* Every name a `needed_by` gives: a picked port or a group picked whole. */
    QSet<QString> m_reasons;
    QHash<QString, QSet<QString>> m_brings;
    QSet<QString> m_resolved;
    QHash<QString, qint64> m_sizes;
    QHash<QString, QString> m_runtimes;
};

}
