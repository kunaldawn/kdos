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

#include "boxprofile.h"

#include <KConfigGroup>
#include <KFormat>
#include <KLocalizedString>
#include <KSharedConfig>

#include <QDir>
#include <QFile>
#include <QLocale>
#include <QRegularExpression>
#include <QThread>

#include <cmath>

using namespace Qt::StringLiterals;

namespace Kdos
{

namespace
{
/* The page's state file: create-time changes still waiting for the box to
 * be made again, one group per box. It is the page's own memory, not a
 * second profile: nothing but this page reads it. */
const auto StateFile = u"kcm_kdos_boxesstaterc"_s;

bool truthy(const QString &v)
{
    return v == "private"_L1 || v == "yes"_L1 || v == "on"_L1 || v == "1"_L1 || v == "true"_L1;
}

const QStringList SharedKeys{u"ipc"_s, u"devices"_s, u"processes"_s, u"home"_s};

/* kdos-box's box_lane(): a base on an image other than KDOS's store images,
 * or an image named with no base, is a development box. */
bool isDevelopmentBox(const QString &base, const QString &image)
{
    if (base.startsWith("image:"_L1)) {
        return !base.startsWith("image:kdos/"_L1);
    }
    return base.isEmpty() && !image.isEmpty();
}

const QStringList YesNoKeys{u"wayland"_s, u"audio"_s, u"gpu"_s};

/* Keys of `kdos-box profile` output that the page shows a control for; a
 * `!` line under any other key is shown at the top of the page. */
bool hasControl(const QString &key)
{
    return BoxProfile::editableKeys().contains(key);
}
}

QString boxProfileDir()
{
    return QDir::homePath() + u"/.config/kdos/boxes"_s;
}

BoxProfile::BoxProfile(QObject *parent)
    : QObject(parent)
    , m_values(QQmlPropertyMap::create(this))
    , m_mechanisms(QQmlPropertyMap::create(this))
    , m_notes(QQmlPropertyMap::create(this))
{
    connect(m_values, &QQmlPropertyMap::valueChanged, this, &BoxProfile::recomputeDirty);
    setValues(defaultValues());
    m_saved = defaultValues();
}

QStringList BoxProfile::editableKeys()
{
    return {u"accent"_s,
            u"grant"_s,
            u"persistence"_s,
            u"network"_s,
            u"ipc"_s,
            u"devices"_s,
            u"processes"_s,
            u"home"_s,
            u"init"_s,
            u"wayland"_s,
            u"audio"_s,
            u"gpu"_s,
            u"x11"_s,
            u"render"_s,
            u"memory"_s,
            u"cpus"_s,
            u"pids"_s,
            u"autostop"_s};
}

QStringList BoxProfile::createTimeKeys()
{
    /* Namespaces (network, ipc, devices, processes), volumes (home, gpu's
     * /dev/dri), the init and the podman limits are flags of `create`.
     * Accent, grant, render, wayland, audio, x11 and autostop are read at
     * each launch — the private runtime directory is filled again for every
     * one — or by KWin and kdos-box gc, and apply without a recreate. */
    return {u"persistence"_s,
            u"network"_s,
            u"ipc"_s,
            u"devices"_s,
            u"processes"_s,
            u"home"_s,
            u"init"_s,
            u"gpu"_s,
            u"memory"_s,
            u"cpus"_s,
            u"pids"_s};
}

QVariantMap BoxProfile::defaultValues(const QString &base, const QString &image)
{
    return {
        {u"accent"_s, u"session"_s},
        {u"grant"_s, QStringList()},
        {u"persistence"_s, u"persistent"_s},
        {u"network"_s, u"host"_s},
        {u"ipc"_s, u"shared"_s},
        {u"devices"_s, u"shared"_s},
        {u"processes"_s, isDevelopmentBox(base, image) ? u"shared"_s : u"private"_s},
        {u"home"_s, u"shared"_s},
        {u"init"_s, u"no"_s},
        {u"wayland"_s, u"yes"_s},
        {u"audio"_s, u"yes"_s},
        {u"gpu"_s, u"yes"_s},
        {u"x11"_s, u"yes"_s},
        {u"render"_s, u"auto"_s},
        {u"memory"_s, 0},
        {u"cpus"_s, 0},
        {u"pids"_s, 0},
        {u"autostop"_s, 0},
    };
}

QStringList BoxProfile::grantVocabulary()
{
    return {u"window-list"_s,
            u"fake-input"_s,
            u"screencast"_s,
            u"data-control"_s,
            u"layer-shell"_s,
            u"output-management"_s,
            u"dpms"_s,
            u"plasma-shell"_s,
            u"input-method"_s,
            u"secrets"_s};
}

int BoxProfile::parseMemoryMiB(const QString &raw)
{
    static const QRegularExpression re(u"^\\s*([0-9]+(?:\\.[0-9]+)?)\\s*([bkmgt]?)i?b?\\s*$"_s, QRegularExpression::CaseInsensitiveOption);
    const auto m = re.match(raw);
    if (!m.hasMatch()) {
        return 0;
    }
    const double n = m.captured(1).toDouble();
    const QString unit = m.captured(2).toLower();
    double mib = 0;
    if (unit.isEmpty() || unit == "b"_L1) {
        mib = n / (1024.0 * 1024.0);    /* podman reads a bare number as bytes */
    } else if (unit == "k"_L1) {
        mib = n / 1024.0;
    } else if (unit == "m"_L1) {
        mib = n;
    } else if (unit == "g"_L1) {
        mib = n * 1024.0;
    } else if (unit == "t"_L1) {
        mib = n * 1024.0 * 1024.0;
    }
    if (n > 0 && mib < 1) {
        return 1;
    }
    return int(std::lround(mib));
}

QString BoxProfile::memorySpelling(int mib)
{
    if (mib <= 0) {
        return QString();
    }
    if (mib % 1024 == 0) {
        return QString::number(mib / 1024) + u'G';
    }
    return QString::number(mib) + u'M';
}

int BoxProfile::parseCpuTenths(const QString &raw)
{
    bool ok = false;
    const double n = raw.trimmed().toDouble(&ok);
    if (!ok || n <= 0) {
        return 0;
    }
    return int(std::lround(n * 10.0));
}

QString BoxProfile::cpuSpelling(int tenths)
{
    if (tenths <= 0) {
        return QString();
    }
    if (tenths % 10 == 0) {
        return QString::number(tenths / 10);
    }
    return QString::number(tenths / 10) + u'.' + QString::number(tenths % 10);
}

int BoxProfile::parseDurationSeconds(const QString &raw)
{
    /* profile_set()'s duration(): a number and an optional unit, h, m or
     * anything else for seconds, and d for the spin box's "1 day". Several
     * such pairs add up, so the spin box's own spelling ("1 hour and 30
     * minutes") reads back as the value it spells. */
    static const QRegularExpression lead(u"^\\s*-?[0-9]"_s);
    static const QRegularExpression re(u"(-?[0-9]+)\\s*([a-zA-Z]?)"_s);
    if (!lead.match(raw).hasMatch()) {
        return 0;
    }
    long long total = 0;
    for (auto it = re.globalMatch(raw); it.hasNext();) {
        const auto m = it.next();
        const long long n = m.captured(1).toLongLong();
        if (n <= 0) {
            return total > 0 ? int(qMin(total, 86400LL * 365)) : 0;
        }
        const QString unit = m.captured(2).toLower();
        total += unit == "d"_L1 ? n * 86400 : unit == "h"_L1 ? n * 3600 : unit == "m"_L1 ? n * 60 : n;
        if (total > 86400LL * 365) {
            break;
        }
    }
    return int(qMin(total, 86400LL * 365));
}

QVariant BoxProfile::normalize(const QString &key, const QString &raw)
{
    const QString v = raw.trimmed();
    if (key == "accent"_L1) {
        return v.isEmpty() || v == "none"_L1 ? u"session"_s : v;
    }
    if (key == "grant"_L1) {
        return v.split(QRegularExpression(u"[,\\s]+"_s), Qt::SkipEmptyParts);
    }
    if (key == "persistence"_L1) {
        return (v == "ephemeral"_L1 || v == "frozen"_L1) ? v : u"persistent"_s;
    }
    if (key == "network"_L1) {
        if (v == "none"_L1) {
            return u"none"_s;
        }
        return truthy(v) ? u"private"_s : u"host"_s;
    }
    if (SharedKeys.contains(key)) {
        return truthy(v) ? u"private"_s : u"shared"_s;
    }
    if (key == "init"_L1) {
        return truthy(v) ? u"yes"_s : u"no"_s;
    }
    if (YesNoKeys.contains(key)) {
        return (truthy(v) || v == "shared"_L1) ? u"yes"_s : u"no"_s;
    }
    if (key == "x11"_L1) {
        /* Only a plain refusal is `no`; kdos-box refuses any other word on
         * its command line, and a hand-edited file keeps the earlier value
         * or the default, `yes`. */
        static const QStringList refused{u"no"_s, u"off"_s, u"0"_s, u"false"_s};
        return refused.contains(v) ? u"no"_s : u"yes"_s;
    }
    if (key == "render"_L1) {
        static const QStringList software{u"software"_s, u"pixman"_s, u"no"_s, u"off"_s, u"0"_s, u"false"_s};
        if (software.contains(v)) {
            return u"software"_s;
        }
        return v == "gpu"_L1 ? u"gpu"_s : u"auto"_s;
    }
    if (key == "memory"_L1) {
        return parseMemoryMiB(v);
    }
    if (key == "cpus"_L1) {
        return parseCpuTenths(v);
    }
    if (key == "pids"_L1) {
        return qMax(0, v.toInt());
    }
    if (key == "autostop"_L1) {
        return parseDurationSeconds(v);
    }
    return v;
}

QString BoxProfile::spell(const QString &key, const QVariant &value)
{
    if (key == "grant"_L1) {
        /* The known names in the vocabulary's order, then any other name
         * the file held, so a name this page has no box for survives. */
        const QStringList names = value.toStringList();
        QStringList out;
        for (const QString &g : grantVocabulary()) {
            if (names.contains(g)) {
                out << g;
            }
        }
        for (const QString &g : names) {
            if (!out.contains(g)) {
                out << g;
            }
        }
        return out.join(u',');
    }
    if (key == "memory"_L1) {
        return memorySpelling(value.toInt());
    }
    if (key == "cpus"_L1) {
        return cpuSpelling(value.toInt());
    }
    if (key == "pids"_L1) {
        return QString::number(qMax(0, value.toInt()));
    }
    if (key == "autostop"_L1) {
        const int s = qMax(0, value.toInt());
        return s ? QString::number(s) + u's' : u"0"_s;
    }
    return value.toString();
}

void BoxProfile::setValues(const QVariantMap &v)
{
    for (auto it = v.cbegin(); it != v.cend(); ++it) {
        m_values->insert(it.key(), it.value());
    }
}

void BoxProfile::loadFile(const QString &name)
{
    /* Another box's report says nothing about this one: until this box's
     * arrives, no note is shown. The same box reloaded keeps its report,
     * which the caller refreshes. */
    if (name != m_name) {
        for (const QString &key : editableKeys()) {
            m_notes->insert(key, QStringList());
            m_mechanisms->insert(key, QString());
        }
        m_generalNotes.clear();
        m_staleKeys.clear();
        m_notesLoaded = false;
        Q_EMIT notesChanged();
    }
    m_name = name;
    m_base.clear();
    m_image.clear();
    m_described = false;
    m_otherGrants.clear();

    /* The `processes` default depends on `base`, which a hand-written file
     * may put after `processes`, so the whole file is read before the
     * defaults are taken. */
    QList<std::pair<QString, QString>> pairs;
    QFile f(boxProfileDir() + u'/' + name + u".conf"_s);
    if (f.open(QIODevice::ReadOnly)) {
        m_described = true;
        const auto lines = QString::fromUtf8(f.readAll()).split(u'\n');
        for (const QString &raw : lines) {
            const QString line = raw.trimmed();
            if (line.isEmpty() || line.startsWith(u'#')) {
                continue;
            }
            const int eq = line.indexOf(u'=');
            if (eq < 0) {
                continue;
            }
            const QString key = line.left(eq).trimmed();
            const QString value = line.mid(eq + 1);
            if (key == "base"_L1) {
                m_base = value.trimmed();
            } else if (key == "image"_L1) {
                m_image = value.trimmed();
            }
            pairs.append({key, value});
        }
    }
    QVariantMap vals = defaultValues(m_base, m_image);
    for (const auto &[key, value] : std::as_const(pairs)) {
        if (vals.contains(key)) {
            vals.insert(key, normalize(key, value));
        }
    }
    const QStringList vocab = grantVocabulary();
    for (const QString &g : vals.value(u"grant"_s).toStringList()) {
        if (!vocab.contains(g)) {
            m_otherGrants << g;
        }
    }

    m_saved = vals;
    setValues(vals);
    loadPending();
    recomputeDirty();
    Q_EMIT loaded();
}

void BoxProfile::startNew(const QString &base)
{
    m_name.clear();
    m_image.clear();
    m_base = base;
    m_described = false;
    m_otherGrants.clear();
    m_pending.clear();
    m_pendingSince = QDateTime();
    m_saved = defaultValues(m_base);
    setValues(m_saved);
    recomputeDirty();
    Q_EMIT pendingChanged();
    Q_EMIT loaded();
}

void BoxProfile::applyReport(const QString &report)
{
    static const QRegularExpression keyLine(u"^([a-z][a-z0-9-]*)\\s*= ?(.*)$"_s);
    static const QRegularExpression noteLine(u"^\\s+!\\s*(.*)$"_s);

    QMap<QString, QStringList> notes;
    QStringList general;
    QMap<QString, QString> mech;
    QString last;
    QString firstLimit;
    bool labelled = false;

    const auto lines = report.split(u'\n');
    for (const QString &line : lines) {
        const auto n = noteLine.match(line);
        if (n.hasMatch()) {
            const QString text = n.captured(1).trimmed();
            if (text.isEmpty()) {
                continue;
            }
            /* A note that names the profile file (an unknown key, or a
             * value its key does not take) belongs to no control; nor does
             * one under a key the page does not show. */
            if (last.isEmpty() || !hasControl(last) || text.startsWith(u"boxes/"_s)) {
                general << text;
            } else if (text.startsWith(u"the limits hold"_s) && !firstLimit.isEmpty()) {
                /* kdos-box prints its note on the limits, which is about
                 * all of them, after the last limit row; it sits once,
                 * under the first limit the profile sets. */
                notes[firstLimit] << text;
            } else {
                notes[last] << text;
                /* The one note that is about two keys names both. */
                if (last == "gpu"_L1 && text.contains(u"audio="_s)) {
                    notes[u"audio"_s] << text;
                }
            }
            continue;
        }
        const auto k = keyLine.match(line);
        if (!k.hasMatch()) {
            continue;
        }
        last = k.captured(1);
        /* `created = matches|differs|unrecorded`: the first two are said
         * only of a container whose label records what it was made with. */
        if (last == "created"_L1) {
            const QString state = k.captured(2).trimmed().section(u' ', 0, 0);
            labelled = state == "matches"_L1 || state == "differs"_L1;
            continue;
        }
        if (last == "accent"_L1 || last == "grant"_L1 || last == "base"_L1 || last == "box"_L1 || last == "image"_L1) {
            continue;
        }
        /* `key = <value padded to 11> <what enforces it>`: every key with a
         * mechanism has a one-word value. */
        const QString rest = k.captured(2).trimmed();
        const int sp = rest.indexOf(u' ');
        mech.insert(last, sp < 0 ? QString() : rest.mid(sp + 1).trimmed());
        /* A limit row names its podman flag only when the profile sets it. */
        if (firstLimit.isEmpty() && sp >= 0 && (last == "memory"_L1 || last == "cpus"_L1 || last == "pids"_L1)) {
            firstLimit = last;
        }
    }

    for (const QString &key : editableKeys()) {
        m_notes->insert(key, notes.value(key));
        m_mechanisms->insert(key, mech.value(key));
    }
    /* `created: network, memory differ — …`: the keys sit between the
     * colon and the verb, comma-separated, spelled as the file spells them. */
    static const QRegularExpression staleLine(u"created: (.+?) differs? "_s);
    m_staleKeys.clear();
    for (const QString &text : std::as_const(general)) {
        if (!isRecreateNote(text)) {
            continue;
        }
        const auto m = staleLine.match(text);
        if (m.hasMatch()) {
            for (const QString &key : m.captured(1).split(u',')) {
                const QString k = key.trimmed();
                if (!k.isEmpty() && !m_staleKeys.contains(k)) {
                    m_staleKeys << k;
                }
            }
        }
    }

    /* A LABELLED CONTAINER'S REPORT IS THE WHOLE TRUTH: a remembered key
     * its `!` line does not name is at the value the container was made
     * with, whichever write set it back — this page's or `kdos-box
     * profile`'s in a terminal. A container with no label reports nothing
     * to compare with, so the page's memory stands for it. */
    if (labelled && !m_name.isEmpty() && !m_pending.isEmpty()) {
        QStringList kept = m_pending;
        kept.removeIf([this](const QString &k) {
            return !m_staleKeys.contains(k);
        });
        if (kept != m_pending) {
            savePending(kept, kept.isEmpty() ? QDateTime() : m_pendingSince);
        }
    }

    m_generalNotes = general;
    m_notesLoaded = true;
    Q_EMIT notesChanged();
}

QString BoxProfile::markup(const QString &text, bool sentence)
{
    /* A key=value is a setting spelled as a prompt takes it; the trailing
     * stop of a sentence is not part of the value. */
    static const QRegularExpression code(u"`([^`]+)`|(?<![\\w$/=-])([A-Za-z_][A-Za-z0-9_-]*=[^\\s,;)`]*[^\\s,;)`.])"_s);
    static const QRegularExpression plainWord(u"^[a-z]+\\b(?![/.=_-])"_s);

    QString out = u"<span>"_s;
    qsizetype at = 0;
    bool first = true;
    auto plain = [&](QString seg) {
        if (first && sentence && plainWord.match(seg).hasMatch()) {
            seg[0] = seg.at(0).toUpper();
        }
        if (!seg.isEmpty()) {
            first = false;
        }
        out += seg.toHtmlEscaped();
    };
    auto it = code.globalMatch(text);
    while (it.hasNext()) {
        const auto m = it.next();
        plain(text.mid(at, m.capturedStart() - at));
        const QString word = m.captured(1).isEmpty() ? m.captured(2) : m.captured(1);
        out += u"<code>"_s + word.toHtmlEscaped() + u"</code>"_s;
        first = false;
        at = m.capturedEnd();
    }
    plain(text.mid(at));
    return out + u"</span>"_s;
}

QString BoxProfile::noteMarkup(const QString &text) const
{
    return markup(text, true);
}

QString BoxProfile::mechanismMarkup(const QString &text) const
{
    return markup(text, false);
}

QString BoxProfile::name() const
{
    return m_name;
}

bool BoxProfile::isDescribed() const
{
    return m_described;
}

QQmlPropertyMap *BoxProfile::values() const
{
    return m_values;
}

QQmlPropertyMap *BoxProfile::mechanisms() const
{
    return m_mechanisms;
}

QQmlPropertyMap *BoxProfile::notes() const
{
    return m_notes;
}

QStringList BoxProfile::generalNotes() const
{
    return m_generalNotes;
}

bool BoxProfile::notesLoaded() const
{
    return m_notesLoaded;
}

QStringList BoxProfile::staleKeys() const
{
    return m_staleKeys;
}

bool BoxProfile::isRecreateNote(const QString &note)
{
    return note.contains(u"written after"_s) && note.contains(u"created"_s);
}

QStringList BoxProfile::otherGrants() const
{
    return m_otherGrants;
}

QStringList BoxProfile::savedGrants() const
{
    return m_saved.value(u"grant"_s).toStringList();
}

bool BoxProfile::isDirty() const
{
    return m_dirty;
}

bool BoxProfile::isAtDefaults() const
{
    return m_atDefaults;
}

QStringList BoxProfile::changedKeys() const
{
    QStringList out;
    for (const QString &key : editableKeys()) {
        /* Compared spelled, so `4G` against 4096 MiB, or a grant list in
         * another order, is not a change. */
        if (spell(key, m_values->value(key)) != spell(key, m_saved.value(key))) {
            out << key;
        }
    }
    return out;
}

QStringList BoxProfile::changedArguments() const
{
    QStringList out;
    for (const QString &key : changedKeys()) {
        out << key + u'=' + spell(key, m_values->value(key));
    }
    return out;
}

void BoxProfile::recomputeDirty()
{
    const bool dirty = !changedKeys().isEmpty();
    const QVariantMap defs = defaultValues(m_base, m_image);
    bool atDefaults = true;
    for (const QString &key : editableKeys()) {
        if (spell(key, m_values->value(key)) != spell(key, defs.value(key))) {
            atDefaults = false;
            break;
        }
    }
    if (dirty != m_dirty || atDefaults != m_atDefaults) {
        m_dirty = dirty;
        m_atDefaults = atDefaults;
        Q_EMIT dirtyChanged();
    }
}

void BoxProfile::resetToDefaults()
{
    /* A grant this page has no box for is kept: Defaults resets what the
     * page shows, and a name it does not show is not its to drop. */
    QVariantMap defs = defaultValues(m_base, m_image);
    defs.insert(u"grant"_s, m_otherGrants);
    setValues(defs);
    recomputeDirty();
    Q_EMIT loaded();
}

void BoxProfile::discardEdits()
{
    setValues(m_saved);
    recomputeDirty();
    Q_EMIT loaded();
}

QStringList BoxProfile::pendingRecreate() const
{
    return m_pending;
}

void BoxProfile::loadPending()
{
    const KConfigGroup g(KSharedConfig::openStateConfig(StateFile), m_name);
    m_pending = g.readEntry("PendingKeys", QStringList());
    const qint64 since = g.readEntry("Since", qint64(0));
    m_pendingSince = since > 0 ? QDateTime::fromSecsSinceEpoch(since) : QDateTime();
    Q_EMIT pendingChanged();
}

void BoxProfile::savePending(const QStringList &keys, const QDateTime &since)
{
    KSharedConfigPtr cfg = KSharedConfig::openStateConfig(StateFile);
    KConfigGroup g(cfg, m_name);
    if (keys.isEmpty()) {
        g.deleteGroup();
    } else {
        g.writeEntry("PendingKeys", keys);
        g.writeEntry("Since", since.toSecsSinceEpoch());
    }
    cfg->sync();
    m_pending = keys;
    m_pendingSince = since;
    Q_EMIT pendingChanged();
}

void BoxProfile::reloadPending()
{
    loadPending();
}

void BoxProfile::recordPendingRecreate(const QString &box, const QStringList &keys)
{
    if (box.isEmpty() || keys.isEmpty()) {
        return;
    }
    KSharedConfigPtr cfg = KSharedConfig::openStateConfig(StateFile);
    KConfigGroup g(cfg, box);
    QStringList merged = g.readEntry("PendingKeys", QStringList());
    for (const QString &k : keys) {
        if (!merged.contains(k)) {
            merged << k;
        }
    }
    g.writeEntry("PendingKeys", merged);
    if (g.readEntry("Since", qint64(0)) <= 0) {
        g.writeEntry("Since", QDateTime::currentDateTime().toSecsSinceEpoch());
    }
    cfg->sync();
}

void BoxProfile::dropPendingRecreate(const QString &box, const QStringList &keys)
{
    if (box.isEmpty() || keys.isEmpty()) {
        return;
    }
    KSharedConfigPtr cfg = KSharedConfig::openStateConfig(StateFile);
    KConfigGroup g(cfg, box);
    QStringList kept = g.readEntry("PendingKeys", QStringList());
    kept.removeIf([&keys](const QString &k) {
        return keys.contains(k);
    });
    if (kept.isEmpty()) {
        g.deleteGroup();
    } else {
        g.writeEntry("PendingKeys", kept);
    }
    cfg->sync();
}

QStringList BoxProfile::keysBackToCreated(const QString &output)
{
    /* The key list is the file's spellings joined by ", ", and the sentence
     * before it ends in a full stop, which no key holds. */
    static const QRegularExpression back(u"([a-z][a-z0-9, -]*?) (?:is|are) what the box was created with"_s);
    QStringList keys;
    const auto m = back.match(output);
    if (m.hasMatch()) {
        for (const QString &key : m.captured(1).split(u',')) {
            const QString k = key.trimmed();
            if (!k.isEmpty()) {
                keys << k;
            }
        }
    }
    return keys;
}

void BoxProfile::clearPendingRecreate()
{
    if (!m_name.isEmpty() && !m_pending.isEmpty()) {
        savePending({}, QDateTime());
    }
}

void BoxProfile::reconcilePending(bool hasContainer, const QDateTime &created)
{
    if (m_pending.isEmpty()) {
        return;
    }
    if (!hasContainer || (created.isValid() && m_pendingSince.isValid() && created > m_pendingSince)) {
        clearPendingRecreate();
    }
}

QString BoxProfile::formatDuration(int seconds) const
{
    if (seconds <= 0) {
        return i18nc("@item:inlistbox stop an idle box", "Never");
    }
    /* Spelled here rather than by KFormat::formatSpelloutDuration, whose
     * plurals come from a catalogue an English session does not load and
     * read "1 hour(s)". Every part begins with its number and its unit's
     * first letter is d, h, m or s, which parseDurationSeconds reads back. */
    QStringList parts;
    if (const int d = seconds / 86400) {
        parts << i18ncp("@item part of a duration", "%1 day", "%1 days", d);
    }
    if (const int h = seconds / 3600 % 24) {
        parts << i18ncp("@item part of a duration", "%1 hour", "%1 hours", h);
    }
    if (const int m = seconds / 60 % 60) {
        parts << i18ncp("@item part of a duration", "%1 minute", "%1 minutes", m);
    }
    if (const int sec = seconds % 60) {
        parts << i18ncp("@item part of a duration", "%1 second", "%1 seconds", sec);
    }
    if (parts.size() == 1) {
        return parts.first();
    }
    const QString last = parts.takeLast();
    return i18nc("@item a duration, %1 its larger parts, %2 its last", "%1 and %2", parts.join(u", "_s), last);
}

int BoxProfile::cpuCount() const
{
    return qMax(1, QThread::idealThreadCount());
}

QString BoxProfile::formatCpus(int tenths) const
{
    if (tenths <= 0) {
        return i18nc("@item cpu limit", "All cores");
    }
    if (tenths % 10 == 0) {
        return i18ncp("@item cpu limit", "%1 core", "%1 cores", tenths / 10);
    }
    return i18nc("@item cpu limit, %1 a fractional number of cores", "%1 cores", cpuSpelling(tenths));
}

int BoxProfile::memoryFromText(const QString &text) const
{
    QString t = text;
    t.replace(u',', u'.');
    /* kdos-box refuses a limit under 6 MiB, podman's floor, so a smaller
     * one typed here is raised to it rather than written and refused. */
    const int mib = parseMemoryMiB(t);
    return mib > 0 ? qMax(mib, 6) : mib;
}

int BoxProfile::durationFromText(const QString &text) const
{
    return parseDurationSeconds(text);
}

int BoxProfile::cpusFromText(const QString &text) const
{
    QString t = text.trimmed();
    t.replace(u',', u'.');
    const int sp = t.indexOf(u' ');
    return parseCpuTenths(sp < 0 ? t : t.left(sp));
}

QString BoxProfile::formatPids(int n) const
{
    if (n <= 0) {
        return i18nc("@item process limit", "No limit");
    }
    return QLocale().toString(n);
}

int BoxProfile::pidsFromText(const QString &text) const
{
    QString digits = text;
    digits.remove(QRegularExpression(u"[^0-9]"_s));
    bool ok = false;
    const int n = digits.left(9).toInt(&ok);
    return ok ? n : 0;
}

QValidator *BoxProfile::limitValidator(const QString &key)
{
    QValidator *&v = m_validators[key];
    if (!v) {
        v = new LimitValidator(this, key, this);
    }
    return v;
}

LimitValidator::LimitValidator(const BoxProfile *profile, const QString &key, QObject *parent)
    : QValidator(parent)
    , m_profile(profile)
    , m_key(key)
{
}

QString LimitValidator::spelled(const QString &text) const
{
    if (m_key == "memory"_L1) {
        return m_profile->formatMemory(m_profile->memoryFromText(text));
    }
    if (m_key == "cpus"_L1) {
        return m_profile->formatCpus(m_profile->cpusFromText(text));
    }
    if (m_key == "pids"_L1) {
        return m_profile->formatPids(m_profile->pidsFromText(text));
    }
    return m_profile->formatDuration(m_profile->durationFromText(text));
}

QValidator::State LimitValidator::validate(QString &input, int &pos) const
{
    Q_UNUSED(pos)
    return input == spelled(input) ? Acceptable : Intermediate;
}

void LimitValidator::fixup(QString &input) const
{
    input = spelled(input);
}

QString BoxProfile::formatMemory(int mib) const
{
    if (mib <= 0) {
        return i18nc("@item memory limit", "No limit");
    }
    return KFormat().formatByteSize(double(mib) * 1024.0 * 1024.0, 1, KFormat::IECBinaryDialect);
}

}
