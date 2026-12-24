/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   ksystemstats-kdos — what the sensors are read from
 */

#include "kdosstats.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>

#include <sys/stat.h>
#include <unistd.h>

namespace Kdos
{

namespace
{
const QLatin1String ScopePrefix("app-kdos-");
const QLatin1String ScopeSuffix(".scope");

/* sysfs files are small, and a file that grew past this is not one of them. */
constexpr qint64 MaxSysfsRead = 64 * 1024;

QByteArray readSmall(const QString &path, bool *ok = nullptr)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        if (ok) {
            *ok = false;
        }
        return {};
    }
    if (ok) {
        *ok = true;
    }
    return f.read(MaxSysfsRead);
}

qint64 readNumber(const QString &path)
{
    bool ok = false;
    const QByteArray b = readSmall(path, &ok).trimmed();
    if (!ok) {
        return -1;
    }
    if (b == "max") {
        return 0;
    }
    bool num = false;
    const qint64 v = b.toLongLong(&num);
    return num && v >= 0 ? v : -1;
}

/* systemd's escaping: `\xHH` for each byte that may not stand in a unit name.
 * Anything that is not a well-formed escape is taken literally. */
QString unescapeUnit(const QString &s)
{
    QByteArray out;
    const QByteArray in = s.toUtf8();
    for (qsizetype i = 0; i < in.size(); ++i) {
        if (in[i] == '\\' && i + 3 < in.size() && in[i + 1] == 'x') {
            bool ok = false;
            const int v = in.mid(i + 2, 2).toInt(&ok, 16);
            if (ok) {
                out.append(char(v));
                i += 3;
                continue;
            }
        }
        out.append(in[i]);
    }
    return QString::fromUtf8(out);
}

void collectScopes(const QString &dir, uid_t uid, QList<BoxScope> &out)
{
    const QDir d(dir);
    const QStringList names = d.entryList({ScopePrefix + QLatin1String("*") + ScopeSuffix}, QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks);
    for (const QString &name : names) {
        const QString box = kdosBoxFromScope(name);
        if (box.isEmpty()) {
            continue;
        }
        const QString path = d.filePath(name);
        struct stat st;
        if (::lstat(QFile::encodeName(path).constData(), &st) != 0 || st.st_uid != uid) {
            continue;
        }
        out.append({box, path});
    }
}

/* A desktop file's [Desktop Entry] group as key → value, with no localised
 * keys: the image is English-only, and a launcher kdos-appbox writes has none. */
QHash<QString, QString> desktopEntry(const QString &path)
{
    QHash<QString, QString> keys;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return keys;
    }
    bool inEntry = false;
    while (!f.atEnd()) {
        const QString line = QString::fromUtf8(f.readLine(4096)).trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        if (line.startsWith(QLatin1Char('['))) {
            if (inEntry) {
                break;
            }
            inEntry = line == QLatin1String("[Desktop Entry]");
            continue;
        }
        if (!inEntry) {
            continue;
        }
        const qsizetype eq = line.indexOf(QLatin1Char('='));
        if (eq <= 0) {
            continue;
        }
        const QString key = line.left(eq).trimmed();
        if (!keys.contains(key)) {
            keys.insert(key, line.mid(eq + 1).trimmed());
        }
    }
    return keys;
}

QString slotLetter(const QJsonValue &v)
{
    return v.isString() ? v.toString().toUpper() : QString();
}
} // namespace

QString kdosBoxFromScope(const QString &scopeName)
{
    if (!scopeName.startsWith(ScopePrefix) || !scopeName.endsWith(ScopeSuffix)) {
        return {};
    }
    const QString middle = scopeName.mid(ScopePrefix.size(), scopeName.size() - ScopePrefix.size() - ScopeSuffix.size());
    const qsizetype dash = middle.lastIndexOf(QLatin1Char('-'));
    if (dash <= 0 || dash == middle.size() - 1) {
        return {};
    }
    const QString n = middle.mid(dash + 1);
    if (!std::all_of(n.cbegin(), n.cend(), [](QChar c) {
            return c.isDigit();
        })) {
        return {};
    }
    const QString box = unescapeUnit(middle.left(dash));
    if (box.isEmpty() || box.contains(QLatin1Char('/'))) {
        return {};
    }
    return box;
}

QList<BoxScope> kdosFindBoxScopes(const QString &root, uid_t uid)
{
    QList<BoxScope> out;
    const QDir r(root);
    const QStringList tops = r.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks);
    for (const QString &top : tops) {
        const QString delegated = r.filePath(top) + QLatin1String("/delegated");
        if (QFileInfo(delegated).isDir()) {
            collectScopes(delegated, uid, out);
        }
    }
    const QString u = QString::number(uid);
    collectScopes(r.filePath(QLatin1String("user.slice/user-%1.slice/user@%1.service/app.slice").arg(u)), uid, out);
    std::sort(out.begin(), out.end(), [](const BoxScope &a, const BoxScope &b) {
        return a.box != b.box ? a.box < b.box : a.path < b.path;
    });
    return out;
}

CgroupCounters kdosReadCgroup(const QString &dir)
{
    CgroupCounters c;
    if (!QFileInfo(dir).isDir()) {
        return c;
    }
    c.present = true;

    bool ok = false;
    const QByteArray events = readSmall(dir + QLatin1String("/cgroup.events"), &ok);
    if (ok) {
        for (const QByteArray &line : events.split('\n')) {
            if (line.startsWith("populated ")) {
                c.populated = line.mid(10).trimmed() != "0";
            }
        }
    }

    const QByteArray cpu = readSmall(dir + QLatin1String("/cpu.stat"), &ok);
    if (ok) {
        for (const QByteArray &line : cpu.split('\n')) {
            if (line.startsWith("usage_usec ")) {
                bool num = false;
                const qint64 v = line.mid(11).trimmed().toLongLong(&num);
                if (num && v >= 0) {
                    c.cpuUsec = v;
                }
            }
        }
    }

    c.memoryBytes = readNumber(dir + QLatin1String("/memory.current"));
    /* podman puts a box's --memory on the container's own libpod-<id> child
     * and leaves the scope at `max`, so the limit the kernel enforces on the
     * box is the tightest finite one of the scope and those children. */
    c.memoryMaxBytes = readNumber(dir + QLatin1String("/memory.max"));
    const QDir d(dir);
    const QStringList pods = d.entryList({QStringLiteral("libpod-*")}, QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks);
    for (const QString &pod : pods) {
        const qint64 v = readNumber(d.filePath(pod) + QLatin1String("/memory.max"));
        if (v > 0 && (c.memoryMaxBytes <= 0 || v < c.memoryMaxBytes)) {
            c.memoryMaxBytes = v;
        }
    }
    c.processes = readNumber(dir + QLatin1String("/pids.current"));

    const QByteArray io = readSmall(dir + QLatin1String("/io.stat"), &ok);
    if (ok) {
        c.readBytes = 0;
        c.writeBytes = 0;
        for (const QByteArray &line : io.split('\n')) {
            for (const QByteArray &field : line.split(' ')) {
                bool num = false;
                if (field.startsWith("rbytes=")) {
                    const qint64 v = field.mid(7).toLongLong(&num);
                    if (num && v > 0) {
                        c.readBytes += v;
                    }
                } else if (field.startsWith("wbytes=")) {
                    const qint64 v = field.mid(7).toLongLong(&num);
                    if (num && v > 0) {
                        c.writeBytes += v;
                    }
                }
            }
        }
    }
    return c;
}

CgroupCounters kdosAddCounters(const CgroupCounters &a, const CgroupCounters &b)
{
    auto add = [](qint64 x, qint64 y) -> qint64 {
        if (x < 0) {
            return y;
        }
        if (y < 0) {
            return x;
        }
        return x + y;
    };
    CgroupCounters c;
    c.present = a.present || b.present;
    c.cpuUsec = add(a.cpuUsec, b.cpuUsec);
    c.memoryBytes = add(a.memoryBytes, b.memoryBytes);
    /* A limit of "max" (0) on either scope leaves the box unlimited. */
    c.memoryMaxBytes = (a.memoryMaxBytes == 0 || b.memoryMaxBytes == 0) ? 0 : add(a.memoryMaxBytes, b.memoryMaxBytes);
    c.readBytes = add(a.readBytes, b.readBytes);
    c.writeBytes = add(a.writeBytes, b.writeBytes);
    c.processes = add(a.processes, b.processes);
    return c;
}

/* The `<n>` of `app-kdos-<box>-<n>.scope`, the time kdos-appbox made the
 * scope; -1 for any other name. */
static qint64 scopeTime(const QString &path)
{
    const QString name = path.section(QLatin1Char('/'), -1);
    if (!name.endsWith(QLatin1String(".scope"))) {
        return -1;
    }
    const QString stem = name.chopped(6);
    bool ok = false;
    const qint64 n = stem.section(QLatin1Char('-'), -1).toLongLong(&ok);
    return ok ? n : -1;
}

QHash<QString, CgroupCounters> kdosReadBoxScopes(const QList<BoxScope> &scopes)
{
    QHash<QString, CgroupCounters> live;
    QHash<QString, CgroupCounters> newest;
    QHash<QString, qint64> newestTime;
    for (const BoxScope &s : scopes) {
        const CgroupCounters c = kdosReadCgroup(s.path);
        if (!c.present) {
            continue;
        }
        if (c.populated) {
            live.insert(s.box, live.contains(s.box) ? kdosAddCounters(live.value(s.box), c) : c);
        }
        const qint64 t = scopeTime(s.path);
        if (!newest.contains(s.box) || t > newestTime.value(s.box)) {
            newest.insert(s.box, c);
            newestTime.insert(s.box, t);
        }
    }
    /* A stopped box holds no memory limit, since podman removes the
     * libpod-<id> child that carries it, and nothing of it runs: its
     * memory, limit and processes are 0 whatever the empty scope still
     * shows, and only its counters run on. */
    for (auto it = newest.begin(); it != newest.end(); ++it) {
        it->memoryBytes = 0;
        it->memoryMaxBytes = 0;
        it->processes = 0;
    }
    for (auto it = live.cbegin(); it != live.cend(); ++it) {
        newest.insert(it.key(), it.value());
    }
    return newest;
}

QHash<QString, CgroupCounters> kdosBoxesByProcess(const QString &procRoot, const QString &selfPid, uid_t uid, const QStringList &skip)
{
    QHash<QString, CgroupCounters> out;
    struct stat self;
    if (::stat(QFile::encodeName(procRoot + QLatin1Char('/') + selfPid + QLatin1String("/ns/mnt")).constData(), &self) != 0) {
        return out;
    }
    const qint64 tick = qMax(1L, ::sysconf(_SC_CLK_TCK));
    const qint64 page = qMax(1L, ::sysconf(_SC_PAGESIZE));
    const QDir r(procRoot);
    const QStringList pids = r.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &pid : pids) {
        if (pid.isEmpty() || !std::all_of(pid.cbegin(), pid.cend(), [](QChar c) {
                return c.isDigit();
            })) {
            continue;
        }
        const QString dir = r.filePath(pid);
        struct stat st;
        if (::stat(QFile::encodeName(dir).constData(), &st) != 0 || st.st_uid != uid) {
            continue;
        }
        if (::stat(QFile::encodeName(dir + QLatin1String("/ns/mnt")).constData(), &st) != 0 || (st.st_ino == self.st_ino && st.st_dev == self.st_dev)) {
            continue;
        }
        QString box;
        bool ok = false;
        QFile envf(dir + QLatin1String("/environ"));
        if (!envf.open(QIODevice::ReadOnly)) {
            continue;
        }
        const QByteArray env = envf.read(MaxSysfsRead);
        for (const QByteArray &kv : env.split('\0')) {
            if (kv.startsWith("KDOS_BOX=")) {
                box = QString::fromUtf8(kv.mid(9));
                break;
            }
        }
        if (box.isEmpty() || box.contains(QLatin1Char('/')) || skip.contains(box)) {
            continue;
        }

        CgroupCounters c;
        c.present = true;
        c.memoryMaxBytes = 0;
        c.processes = 1;
        const QByteArray stat = readSmall(dir + QLatin1String("/stat"), &ok);
        const qsizetype close = stat.lastIndexOf(')');
        if (ok && close > 0) {
            /* After the command's closing parenthesis: field 3, the state,
             * so utime, stime, cutime and cstime (14-17) are 11-14. */
            const QList<QByteArray> f = stat.mid(close + 2).split(' ');
            if (f.size() > 14) {
                qint64 ticks = 0;
                for (int i = 11; i <= 14; ++i) {
                    ticks += qMax(0LL, f[i].toLongLong());
                }
                c.cpuUsec = ticks * 1000000 / tick;
            }
        }
        const QByteArray rollup = readSmall(dir + QLatin1String("/smaps_rollup"), &ok);
        if (ok) {
            for (const QByteArray &line : rollup.split('\n')) {
                if (line.startsWith("Pss:")) {
                    c.memoryBytes = line.mid(4).trimmed().split(' ').value(0).toLongLong() * 1024;
                    break;
                }
            }
        }
        if (c.memoryBytes < 0) {
            const QList<QByteArray> m = readSmall(dir + QLatin1String("/statm"), &ok).split(' ');
            if (ok && m.size() > 1) {
                c.memoryBytes = m[1].toLongLong() * page;
            }
        }
        const QByteArray io = readSmall(dir + QLatin1String("/io"), &ok);
        if (ok) {
            for (const QByteArray &line : io.split('\n')) {
                if (line.startsWith("read_bytes:")) {
                    c.readBytes = line.mid(11).trimmed().toLongLong();
                } else if (line.startsWith("write_bytes:")) {
                    c.writeBytes = line.mid(12).trimmed().toLongLong();
                }
            }
        }
        out.insert(box, out.contains(box) ? kdosAddCounters(out.value(box), c) : c);
    }
    return out;
}

QHash<QString, BoxLauncher> kdosBoxLaunchers(const QStringList &dirs)
{
    QHash<QString, BoxLauncher> out;
    QHash<QString, bool> exact;
    for (const QString &dir : dirs) {
        const QDir d(dir);
        QStringList files = d.entryList({QStringLiteral("*.desktop")}, QDir::Files | QDir::Readable);
        files.sort();
        for (const QString &file : files) {
            const auto keys = desktopEntry(d.filePath(file));
            const QString box = keys.value(QStringLiteral("X-KDOS-Box"));
            if (box.isEmpty()) {
                continue;
            }
            /* The launcher named exactly for the box is the box's own; a
             * multi-launcher pack's others name it only when it has none. */
            const bool isExact = file == box + QLatin1String(".desktop");
            if (out.contains(box) && (exact.value(box) || !isExact)) {
                continue;
            }
            out.insert(box, {keys.value(QStringLiteral("Name")), keys.value(QStringLiteral("Icon"))});
            exact.insert(box, isExact);
        }
    }
    return out;
}

EnergyReport kdosParseEnergyReport(const QByteArray &reply)
{
    EnergyReport r;
    const QByteArray t = reply.trimmed();
    if (t.startsWith("err ")) {
        r.error = QString::fromUtf8(t.mid(4));
        return r;
    }
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(t, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject()) {
        r.error = QStringLiteral("not a report");
        return r;
    }
    const QJsonObject o = doc.object();
    r.ok = true;
    r.windowSeconds = o.value(QLatin1String("window_s")).toDouble();
    r.samples = o.value(QLatin1String("samples")).toInt();
    r.domains = o.value(QLatin1String("domains")).toString();
    r.idleFloorWatts = o.value(QLatin1String("idle_floor_w")).toDouble();
    r.floorSettled = o.value(QLatin1String("floor_settled")).toBool();
    r.attributable = o.value(QLatin1String("attributable_fraction")).toDouble();
    r.shortLived = o.value(QLatin1String("short_lived")).toDouble();
    r.suspendedWindows = o.value(QLatin1String("suspended_windows")).toInt();

    QHash<QString, int> seen;
    const QJsonArray apps = o.value(QLatin1String("apps")).toArray();
    for (const QJsonValue &v : apps) {
        const QJsonObject a = v.toObject();
        EnergyApp e;
        e.name = a.value(QLatin1String("name")).toString();
        e.app = a.value(QLatin1String("app")).toString();
        if (e.app.isEmpty()) {
            e.app = e.name;
        }
        e.box = a.value(QLatin1String("box")).toString();
        e.impact = a.value(QLatin1String("impact")).toDouble();
        e.cpuSeconds = a.value(QLatin1String("cpu_s")).toDouble();
        e.gpuShare = a.contains(QLatin1String("gpu_share")) ? a.value(QLatin1String("gpu_share")).toDouble() : -1;
        if (e.app.isEmpty()) {
            continue;
        }
        /* Two rows with one id would be one sensor object: the second is
         * numbered rather than dropped. */
        QString id = kdosEnergyObjectId(e.app, e.box);
        const int n = seen.value(id);
        seen.insert(id, n + 1);
        if (n) {
            id += QLatin1Char('~') + QString::number(n + 1);
        }
        e.id = id;
        r.apps.append(e);
    }
    return r;
}

QString kdosEnergyObjectId(const QString &app, const QString &box)
{
    QString id = box.isEmpty() ? app : app + QLatin1Char('@') + box;
    for (QChar &c : id) {
        const bool keep = (c.unicode() < 128 && c.isLetterOrNumber()) || c == QLatin1Char('.') || c == QLatin1Char('_') || c == QLatin1Char('-')
            || c == QLatin1Char('@');
        if (!keep) {
            c = QLatin1Char('_');
        }
    }
    return id;
}

SlotState kdosParseSlotState(const QByteArray &json)
{
    SlotState s;
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    if (!doc.isObject()) {
        return s;
    }
    const QJsonObject o = doc.object();
    if (!o.value(QLatin1String("configured")).toBool()) {
        return s;
    }
    s.configured = true;
    s.running = slotLetter(o.value(QLatin1String("running")));
    if (s.running.isEmpty()) {
        s.running = slotLetter(o.value(QLatin1String("active")));
    }
    s.next = slotLetter(o.value(QLatin1String("next")));
    s.attempts = o.value(QLatin1String("attempts")).toInt();
    const QString trying = slotLetter(o.value(QLatin1String("trying")));
    s.trial = !trying.isEmpty() && trying == s.running;
    if (s.running == QLatin1String("A") || s.running == QLatin1String("B")) {
        s.other = s.running == QLatin1String("A") ? QStringLiteral("B") : QStringLiteral("A");
        const QJsonObject slots = o.value(QLatin1String("slots")).toObject();
        const QJsonObject mine = slots.value(s.running.toLower()).toObject();
        const QJsonObject theirs = slots.value(s.other.toLower()).toObject();
        s.runningVersion = mine.value(QLatin1String("version")).toString();
        s.runningState = mine.value(QLatin1String("state")).toString();
        s.otherVersion = theirs.value(QLatin1String("version")).toString();
        s.otherState = theirs.value(QLatin1String("state")).toString();
        s.single = s.otherState == QLatin1String("empty");
    }
    return s;
}

bool kdosRootIsLive(const QByteArray &mounts)
{
    for (const QByteArray &line : mounts.split('\n')) {
        const QList<QByteArray> f = line.simplified().split(' ');
        if (f.size() >= 3 && f.at(1) == "/" && f.at(2) == "overlay") {
            return true;
        }
    }
    return false;
}

QString kdosOsVersion(const QByteArray &osRelease)
{
    for (const QByteArray &line : osRelease.split('\n')) {
        if (!line.startsWith("VERSION_ID=")) {
            continue;
        }
        QByteArray v = line.mid(11).trimmed();
        if (v.size() >= 2 && (v.front() == '"' || v.front() == '\'') && v.back() == v.front()) {
            v = v.mid(1, v.size() - 2);
        }
        for (const char c : std::as_const(v)) {
            const bool word = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '+' || c == '-';
            if (!word) {
                return QString();
            }
        }
        return QString::fromLatin1(v);
    }
    return QString();
}

} // namespace Kdos
