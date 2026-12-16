/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   apptreemodel — the Applications page's one tree of groups and programs
 */

#include "apptreemodel.h"

#include <KLocalizedString>

#include <QJsonArray>

#include <algorithm>
#include <iterator>

namespace Kdos
{

/*
 * ONE NODE PER ROW: the root, two branches, their groups, the groups'
 * programs. A group the dump lists with no members is a leaf of its own,
 * picked by its id. `shown` is the children the filter leaves, in the dump's
 * order; a row's place in it is its row number.
 */
struct AppTreeModel::Node {
    QString id;
    QString name;
    QString desc;
    QString kind;
    QString why;
    QString runtime;
    /* The dump's own figure, -1 where it gives none. */
    qint64 bytes = -1;
    /* A native program the live system holds. */
    bool present = false;
    /* m_ticked's key for a leaf, its kind's prefix and its id: the same
     * port in two groups is one key. */
    QString key;
    Node *parent = nullptr;
    std::vector<std::unique_ptr<Node>> children;
    QList<Node *> shown;

    bool leaf() const
    {
        return children.empty() && kind != QLatin1String("branch");
    }
    Node *add(std::unique_ptr<Node> n)
    {
        n->parent = this;
        children.push_back(std::move(n));
        return children.back().get();
    }
};

namespace
{
QString text(const QVariantMap &m, const char *key)
{
    return m.value(QLatin1String(key)).toString();
}

/* A JSON size: an integer, or -1 for null, absent or negative. */
qint64 bytesOf(const QVariant &v)
{
    bool ok = false;
    const qint64 b = v.toLongLong(&ok);
    return ok && !v.isNull() && b >= 0 ? b : -1;
}

/* A resolve dump's size, -1 for null. */
qint64 bytesOf(const QJsonValue &v)
{
    return v.isDouble() && v.toDouble() >= 0 ? static_cast<qint64>(v.toDouble()) : -1;
}
}

AppTreeModel::AppTreeModel(QObject *parent)
    : QAbstractItemModel(parent)
    , m_root(std::make_unique<Node>())
{
}

AppTreeModel::~AppTreeModel() = default;

/*
 * THE DUMP'S TWO LISTS. `native`: {id, title, chosen, why, bytes, members:
 * [{name, desc, bytes, present}]}, `present` true for a port the live
 * system holds and `bytes` null with no index in kinstall's cache.
 * `groups`, the catalogue's: {id, desc, bytes, chosen, members: [{id, name,
 * runtime, bytes}]}. A branch with no group is left out, so a medium with
 * no catalogue shows one branch.
 *
 * The ticks are the model's, not the dump's: a row a dump listed before
 * keeps what the person made of it, and only a row never seen takes its
 * group's `chosen`. A present row is never in the ticks; it reads ticked
 * on its own. The language groups are the exception, applied as the
 * terminal wizard applies them to group ids: only a change of `why` ticks
 * or unticks a group, the untick of the group no longer pointed at first. That untick leaves every port that another native group still
 * holds, one pointed at or ticked whole, so a port two language groups
 * share stays for the other; unticking it would leave that group a partial
 * pick of the ports it does not share.
 */
void AppTreeModel::load(const QVariantMap &apps)
{
    auto root = std::make_unique<Node>();
    const QSet<QString> before = m_ticked;
    QSet<QString> seen;
    QSet<QString> suggested;
    QList<Node *> unsuggest, suggest;

    auto take = [&](Node *leaf, bool chosen) {
        if (leaf->present) {
            m_ticked.remove(leaf->key);
        } else if (chosen && !m_seen.contains(leaf->key)) {
            m_ticked.insert(leaf->key);
        }
        seen.insert(leaf->key);
    };
    auto branch = [&](const char *id, const QString &name) {
        auto b = std::make_unique<Node>();
        b->id = QLatin1String(id);
        b->kind = QStringLiteral("branch");
        b->name = name;
        return root->add(std::move(b));
    };

    const QVariantList native = apps.value(QStringLiteral("native")).toList();
    Node *b = native.isEmpty() ? nullptr : branch("native", i18nc("@title:group", "KDOS applications"));
    for (const QVariant &gv : native) {
        const QVariantMap gm = gv.toMap();
        auto group = std::make_unique<Node>();
        group->id = text(gm, "id");
        group->name = text(gm, "title").isEmpty() ? group->id : text(gm, "title");
        group->kind = QStringLiteral("native");
        group->why = text(gm, "why");
        group->bytes = bytesOf(gm.value(QStringLiteral("bytes")));
        Node *g = b->add(std::move(group));
        const bool chosen = gm.value(QStringLiteral("chosen")).toBool();
        const QVariantList members = gm.value(QStringLiteral("members")).toList();
        for (const QVariant &mv : members) {
            const QVariantMap mm = mv.toMap();
            auto leaf = std::make_unique<Node>();
            leaf->id = text(mm, "name");
            leaf->name = leaf->id;
            leaf->desc = text(mm, "desc");
            leaf->kind = QStringLiteral("native");
            leaf->bytes = bytesOf(mm.value(QStringLiteral("bytes")));
            leaf->present = mm.value(QStringLiteral("present")).toBool();
            leaf->key = QStringLiteral("p:") + leaf->id;
            take(g->add(std::move(leaf)), chosen);
        }
        if (g->children.empty()) {
            g->key = QStringLiteral("g:") + g->id;
            take(g, chosen);
        }
        if (!g->why.isEmpty()) {
            suggested.insert(g->id);
            if (!m_suggested.contains(g->id)) {
                suggest << g;
            }
        } else if (m_suggested.contains(g->id)) {
            unsuggest << g;
        }
    }

    const QVariantList boxed = apps.value(QStringLiteral("groups")).toList();
    b = boxed.isEmpty() ? nullptr : branch("boxed", i18nc("@title:group", "Boxed applications (built after the first login)"));
    for (const QVariant &gv : boxed) {
        const QVariantMap gm = gv.toMap();
        auto group = std::make_unique<Node>();
        group->id = text(gm, "id");
        group->name = text(gm, "desc").isEmpty() ? group->id : text(gm, "desc");
        group->kind = QStringLiteral("boxed");
        group->bytes = bytesOf(gm.value(QStringLiteral("bytes")));
        Node *g = b->add(std::move(group));
        const bool chosen = gm.value(QStringLiteral("chosen")).toBool();
        const QVariantList members = gm.value(QStringLiteral("members")).toList();
        for (const QVariant &mv : members) {
            const QVariantMap mm = mv.toMap();
            auto leaf = std::make_unique<Node>();
            leaf->id = text(mm, "id");
            leaf->name = text(mm, "name").isEmpty() ? leaf->id : text(mm, "name");
            leaf->kind = QStringLiteral("boxed");
            leaf->runtime = text(mm, "runtime");
            leaf->bytes = bytesOf(mm.value(QStringLiteral("bytes")));
            leaf->key = QStringLiteral("a:") + leaf->id;
            take(g->add(std::move(leaf)), chosen);
        }
        if (g->children.empty()) {
            g->key = QStringLiteral("b:") + g->id;
            take(g, chosen);
        }
    }

    m_seen.unite(seen);
    m_suggested = suggested;
    /* Every group in `unsuggest` is under the native branch, the first. */
    QSet<QString> held;
    if (!unsuggest.isEmpty()) {
        for (const auto &g : root->children.front()->children) {
            if (unsuggest.contains(g.get()) || !(suggested.contains(g->id) || whole(g.get()))) {
                continue;
            }
            std::vector<const Node *> leaves;
            collectLeaves(g.get(), leaves);
            for (const Node *l : leaves) {
                held.insert(l->key);
            }
        }
    }
    for (Node *g : std::as_const(unsuggest)) {
        setLeaves(g, false, held);
    }
    for (Node *g : std::as_const(suggest)) {
        setLeaves(g, true, {});
    }

    if (sameRows(m_root.get(), root.get())) {
        takeData(m_root.get(), root.get());
        allChanged(m_root.get());
    } else {
        beginResetModel();
        m_root = std::move(root);
        refilter();
        endResetModel();
    }
    if (m_ticked != before) {
        Q_EMIT picksChanged();
    }
}

/*
 * THE SAME ROWS: every node's id, kind, name and description, in the same
 * order. Those decide the rows the filter shows, so a dump that keeps them
 * changes data and not rows, and the view keeps the groups it has open; the
 * apps dump comes again on every visit to the page.
 */
bool AppTreeModel::sameRows(const Node *a, const Node *b)
{
    if (a->id != b->id || a->kind != b->kind || a->name != b->name || a->desc != b->desc || a->children.size() != b->children.size()) {
        return false;
    }
    for (size_t i = 0; i < a->children.size(); ++i) {
        if (!sameRows(a->children[i].get(), b->children[i].get())) {
            return false;
        }
    }
    return true;
}

void AppTreeModel::takeData(Node *to, const Node *from)
{
    to->why = from->why;
    to->runtime = from->runtime;
    to->bytes = from->bytes;
    to->present = from->present;
    to->key = from->key;
    for (size_t i = 0; i < to->children.size(); ++i) {
        takeData(to->children[i].get(), from->children[i].get());
    }
}

/*
 * THE RESOLVE DUMP: `packages` [{name, picked, needed_by, installed, …}],
 * every package the picks install and none the live root holds, and `boxed`
 * [{id, runtime, bytes}]. `needed_by` names the picks a package is there
 * for, a port or a group picked whole; a group named there says nothing of
 * which of its members needs the package. A size learnt is kept: a later
 * resolution with no index, its sizes null, does not unlearn it.
 */
void AppTreeModel::applyResolution(const QJsonObject &resolution)
{
    m_neededBy.clear();
    m_reasons.clear();
    m_brings.clear();
    m_resolved.clear();
    const QJsonArray packages = resolution.value(QStringLiteral("packages")).toArray();
    for (const QJsonValue &pv : packages) {
        const QJsonObject p = pv.toObject();
        const QString name = p.value(QStringLiteral("name")).toString();
        if (name.isEmpty()) {
            continue;
        }
        m_resolved.insert(name);
        const qint64 installed = bytesOf(p.value(QStringLiteral("installed")));
        if (installed >= 0) {
            m_sizes.insert(QStringLiteral("p:") + name, installed);
        }
        QStringList by;
        const QJsonArray neededBy = p.value(QStringLiteral("needed_by")).toArray();
        for (const QJsonValue &n : neededBy) {
            by << n.toString();
            m_reasons.insert(n.toString());
        }
        if (!by.isEmpty()) {
            m_neededBy.insert(name, by);
        }
        if (!p.value(QStringLiteral("picked")).toBool()) {
            for (const QString &n : std::as_const(by)) {
                m_brings[n].insert(name);
            }
        }
    }
    const QJsonArray boxed = resolution.value(QStringLiteral("boxed")).toArray();
    for (const QJsonValue &bv : boxed) {
        const QJsonObject o = bv.toObject();
        const QString id = o.value(QStringLiteral("id")).toString();
        const qint64 bytes = bytesOf(o.value(QStringLiteral("bytes")));
        if (bytes >= 0) {
            m_sizes.insert(QStringLiteral("a:") + id, bytes);
        }
        const QString runtime = o.value(QStringLiteral("runtime")).toString();
        if (!runtime.isEmpty()) {
            m_runtimes.insert(id, runtime);
        }
    }
    allChanged(m_root.get());
}

void AppTreeModel::toggle(const QModelIndex &index)
{
    Node *n = node(index);
    if (!index.isValid() || !n) {
        return;
    }
    const QSet<QString> before = m_ticked;
    if (n->leaf()) {
        if (n->present || locked(n)) {
            return;
        }
        if (!m_ticked.remove(n->key)) {
            m_ticked.insert(n->key);
        }
    } else {
        setLeaves(n, state(n) != Qt::Checked, {});
    }
    if (m_ticked != before) {
        allChanged(m_root.get());
        Q_EMIT picksChanged();
    }
}

void AppTreeModel::setFilter(const QString &text)
{
    if (text == m_filter) {
        return;
    }
    beginResetModel();
    m_filter = text;
    refilter();
    endResetModel();
    Q_EMIT filterChanged();
}

/*
 * A GROUP WHOLE IS ITS ID, so the answer file names `graphics` and not its
 * six ports, and a port a full group covers is not named again. Whole is
 * every leaf ticked that the live system does not hold, and at least one
 * such leaf. The order is the tree's: the whole groups, then what is
 * picked singly.
 */
QVariantMap AppTreeModel::picks() const
{
    QStringList groups, ports, apps;
    QSet<QString> covered;
    for (const auto &b : m_root->children) {
        const bool native = b->id == QLatin1String("native");
        for (const auto &g : b->children) {
            if (!whole(g.get())) {
                continue;
            }
            (native ? groups : apps) << g->id;
            std::vector<const Node *> leaves;
            collectLeaves(g.get(), leaves);
            for (const Node *l : leaves) {
                covered.insert(l->key);
            }
        }
    }
    for (const auto &b : m_root->children) {
        const bool native = b->id == QLatin1String("native");
        for (const auto &g : b->children) {
            for (const auto &l : g->children) {
                if (!l->present && m_ticked.contains(l->key) && !covered.contains(l->key)) {
                    covered.insert(l->key);
                    (native ? ports : apps) << l->id;
                }
            }
        }
    }
    return {{QStringLiteral("groups"), groups}, {QStringLiteral("ports"), ports}, {QStringLiteral("apps"), apps}};
}

bool AppTreeModel::whole(const Node *group) const
{
    std::vector<const Node *> leaves;
    collectLeaves(group, leaves);
    const bool some = std::any_of(leaves.begin(), leaves.end(), [](const Node *l) {
        return !l->present;
    });
    return some && std::all_of(leaves.begin(), leaves.end(), [this](const Node *l) {
        return l->present || m_ticked.contains(l->key);
    });
}

AppTreeModel::Node *AppTreeModel::node(const QModelIndex &index) const
{
    return index.isValid() ? static_cast<Node *>(index.internalPointer()) : m_root.get();
}

QModelIndex AppTreeModel::indexOf(Node *n) const
{
    if (!n || !n->parent) {
        return {};
    }
    const qsizetype r = n->parent->shown.indexOf(n);
    return r < 0 ? QModelIndex() : createIndex(static_cast<int>(r), 0, n);
}

QModelIndex AppTreeModel::index(int row, int column, const QModelIndex &parent) const
{
    const Node *p = node(parent);
    if (column != 0 || row < 0 || row >= p->shown.size()) {
        return {};
    }
    return createIndex(row, 0, p->shown.at(row));
}

QModelIndex AppTreeModel::parent(const QModelIndex &child) const
{
    return child.isValid() ? indexOf(node(child)->parent) : QModelIndex();
}

int AppTreeModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid() && parent.column() != 0) {
        return 0;
    }
    return static_cast<int>(node(parent)->shown.size());
}

int AppTreeModel::columnCount(const QModelIndex &) const
{
    return 1;
}

QVariant AppTreeModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    const Node *n = node(index);
    switch (role) {
    case Qt::DisplayRole:
    case NameRole:
        return n->name;
    case DescriptionRole:
        return n->desc;
    case SizeRole:
        return size(n);
    case Qt::CheckStateRole:
    case CheckRole:
        return static_cast<int>(state(n));
    case LockedRole:
        return n->leaf() && locked(n);
    case NeededByRole:
        return n->leaf() ? lockers(n) : QStringList();
    case WhyRole:
        return n->why;
    case KindRole:
        return n->kind;
    case ExtraCountRole:
        return extraCount(n);
    case IdRole:
        return n->id;
    case RuntimeRole:
        return n->kind == QLatin1String("boxed") && n->leaf() ? m_runtimes.value(n->id, n->runtime) : QString();
    case PresentRole:
        return n->leaf() && n->present;
    }
    return {};
}

QHash<int, QByteArray> AppTreeModel::roleNames() const
{
    return {
        {NameRole, "name"},
        {DescriptionRole, "description"},
        {SizeRole, "size"},
        {CheckRole, "tickState"},
        {LockedRole, "locked"},
        {NeededByRole, "neededBy"},
        {WhyRole, "why"},
        {KindRole, "kind"},
        {ExtraCountRole, "extraCount"},
        {IdRole, "itemId"},
        {RuntimeRole, "runtime"},
        {PresentRole, "present"},
    };
}

void AppTreeModel::collectLeaves(const Node *n, std::vector<const Node *> &out) const
{
    if (n->leaf()) {
        out.push_back(n);
        return;
    }
    for (const auto &c : n->children) {
        collectLeaves(c.get(), out);
    }
}

bool AppTreeModel::ticked(const Node *leaf) const
{
    return leaf->present || m_ticked.contains(leaf->key) || locked(leaf);
}

bool AppTreeModel::locked(const Node *leaf) const
{
    return !lockers(leaf).isEmpty();
}

/*
 * THE PICKS HOLDING A LEAF: of what the last resolution gives as its
 * `needed_by`, each still ticked. Only a native port has any: a resolution
 * names no boxed app as needed, and no package the live system holds. A
 * native group that has the leaf as a member is left out: it names its
 * members because it is how they were picked, and keeping it would lock
 * every member of a group picked whole, its own tick holding it.
 */
QStringList AppTreeModel::lockers(const Node *leaf) const
{
    QStringList by;
    if (leaf->present || !leaf->key.startsWith(QLatin1String("p:"))) {
        return by;
    }
    const QStringList all = m_neededBy.value(leaf->id);
    std::copy_if(all.begin(), all.end(), std::back_inserter(by), [this, leaf](const QString &b) {
        const Node *g = nativeGroup(b);
        return active(b, g) && !(g && holds(g, leaf));
    });
    return by;
}

/* The native group of that id, or null. */
const AppTreeModel::Node *AppTreeModel::nativeGroup(const QString &id) const
{
    for (const auto &b : m_root->children) {
        if (b->id != QLatin1String("native")) {
            continue;
        }
        for (const auto &g : b->children) {
            if (g->id == id) {
                return g.get();
            }
        }
    }
    return nullptr;
}

bool AppTreeModel::holds(const Node *group, const Node *leaf) const
{
    return std::any_of(group->children.begin(), group->children.end(), [leaf](const auto &l) {
        return l->key == leaf->key;
    });
}

/*
 * A PICK THE LAST RESOLUTION NAMED IS STILL TICKED: the port, or a leaf of
 * `group`, the native group of that id. Judged on the ticks as they stand,
 * so an untick frees what it locked at once, before the next resolution
 * answers.
 */
bool AppTreeModel::active(const QString &name, const Node *group) const
{
    if (m_ticked.contains(QStringLiteral("p:") + name) || m_ticked.contains(QStringLiteral("g:") + name)) {
        return true;
    }
    return group && std::any_of(group->children.begin(), group->children.end(), [this](const auto &l) {
        return m_ticked.contains(l->key);
    });
}

Qt::CheckState AppTreeModel::state(const Node *n) const
{
    std::vector<const Node *> leaves;
    collectLeaves(n, leaves);
    const auto on = std::count_if(leaves.begin(), leaves.end(), [this](const Node *l) {
        return ticked(l);
    });
    if (on == 0) {
        return Qt::Unchecked;
    }
    return on == static_cast<qsizetype>(leaves.size()) ? Qt::Checked : Qt::PartiallyChecked;
}

/*
 * A SIZE IS KNOWN OR IT IS -1. A leaf the live system holds adds 0. Any
 * other leaf's is the dump's, else what a resolution learnt of it; a
 * resolution never lists a present one, so without the 0 its size and
 * every sum over it would stay unknown. A group's is the dump's where it
 * gives one (the catalogue's estimate, or the index's sum of a native
 * group's programs), else the sum of its programs when every one is
 * known; a branch's the sum of its groups on the same terms. A sum over an
 * unknown would read as a size it is not.
 */
qint64 AppTreeModel::size(const Node *n) const
{
    if (n->present) {
        return 0;
    }
    if (n->bytes >= 0) {
        return n->bytes;
    }
    if (n->leaf()) {
        return m_sizes.value(n->key, -1);
    }
    if (n->children.empty()) {
        return -1;
    }
    qint64 sum = 0;
    for (const auto &c : n->children) {
        const qint64 s = size(c.get());
        if (s < 0) {
            return -1;
        }
        sum += s;
    }
    return sum;
}

/*
 * "+N PACKAGES": what the last resolution installs for a ticked row that
 * nobody picked, counted once however many of the row's picks need it. A
 * group's is over its ticked ports and its own id; a program the live
 * system holds brings 0, its closure being on the system with it. -1 for
 * an unticked row, a boxed one, a lock, a pick the resolution has not seen
 * yet, and a program in a group the resolution names as a reason: what the
 * group brings is not split among its members, so a member's own share is
 * not known and 0 would read as nothing.
 */
int AppTreeModel::extraCount(const Node *n) const
{
    if (n->kind != QLatin1String("native") || state(n) == Qt::Unchecked) {
        return -1;
    }
    if (n->leaf()) {
        if (n->present) {
            return 0;
        }
        const QString pick = n->key.mid(2);
        if (!m_ticked.contains(n->key) || (!m_resolved.contains(pick) && !m_brings.contains(pick)) || namedGroupHolds(n)) {
            return -1;
        }
        return static_cast<int>(m_brings.value(pick).size());
    }
    QSet<QString> brings = m_brings.value(n->id);
    bool any = m_brings.contains(n->id);
    for (const auto &l : n->children) {
        if (l->present) {
            any = true;
            continue;
        }
        if (!m_ticked.contains(l->key)) {
            continue;
        }
        if (!m_resolved.contains(l->id)) {
            return -1;
        }
        brings.unite(m_brings.value(l->id));
        any = true;
    }
    return any ? static_cast<int>(brings.size()) : -1;
}

/* A native group holding this program is a `needed_by` of the last
 * resolution. */
bool AppTreeModel::namedGroupHolds(const Node *leaf) const
{
    for (const auto &b : m_root->children) {
        if (b->id != QLatin1String("native")) {
            continue;
        }
        for (const auto &g : b->children) {
            if (m_reasons.contains(g->id) && holds(g.get(), leaf)) {
                return true;
            }
        }
    }
    return false;
}

void AppTreeModel::setLeaves(Node *n, bool on, const QSet<QString> &keep)
{
    std::vector<const Node *> leaves;
    collectLeaves(n, leaves);
    for (const Node *l : leaves) {
        if (l->present || keep.contains(l->key)) {
            continue;
        }
        if (on) {
            m_ticked.insert(l->key);
        } else {
            m_ticked.remove(l->key);
        }
    }
}

/*
 * THE FILTER. A program shows when its name, id or description holds the
 * text; a group when it holds it itself, and then with all its programs, or
 * when one of its programs shows; a branch when a group under it shows.
 */
void AppTreeModel::refilter()
{
    const QString f = m_filter.trimmed();
    auto hit = [&f](const Node *n) {
        return f.isEmpty() || n->name.contains(f, Qt::CaseInsensitive) || n->id.contains(f, Qt::CaseInsensitive)
            || n->desc.contains(f, Qt::CaseInsensitive);
    };
    m_root->shown.clear();
    for (const auto &b : m_root->children) {
        b->shown.clear();
        for (const auto &g : b->children) {
            g->shown.clear();
            const bool whole = hit(g.get());
            for (const auto &l : g->children) {
                if (whole || hit(l.get())) {
                    g->shown << l.get();
                }
            }
            if (whole || !g->shown.isEmpty()) {
                b->shown << g.get();
            }
        }
        if (!b->shown.isEmpty()) {
            m_root->shown << b.get();
        }
    }
}

/* Every shown row's data: one tick changes its group's and branch's state,
 * the same port's in another group, and the locks of what it needs. */
void AppTreeModel::allChanged(Node *n)
{
    if (n->shown.isEmpty()) {
        return;
    }
    const QModelIndex parent = indexOf(n);
    Q_EMIT dataChanged(index(0, 0, parent), index(static_cast<int>(n->shown.size()) - 1, 0, parent));
    for (Node *c : std::as_const(n->shown)) {
        allChanged(c);
    }
}

}
