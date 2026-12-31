/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   answers — what the pages collect, as kinstall's answer file
 */

#include "answers.h"

#include <QRegularExpression>

#include <utility>

namespace Kdos
{

namespace
{
/* One `key = value` line. A value is flattened onto its line whatever it
 * holds: the pages refuse a line break before it gets here, and a line break
 * that got here anyway must not become a second key. */
QString line(const char *key, const QString &value)
{
    QString v = value;
    v.replace(QLatin1Char('\n'), QLatin1Char(' ')).replace(QLatin1Char('\r'), QLatin1Char(' '));
    return QStringLiteral("%1 = %2\n").arg(QLatin1String(key), v);
}

QString flag(bool on)
{
    return on ? QStringLiteral("1") : QStringLiteral("0");
}
}

Answers::Answers(QObject *parent)
    : QObject(parent)
{
}

bool Answers::storeKept() const
{
    return m_alienApps && !m_oem && m_username == QLatin1String("kdos");
}

bool Answers::storeUndecided() const
{
    return m_alienApps && !m_oem && m_username.isEmpty();
}

QString Answers::probeKey() const
{
    return m_swap + QLatin1Char(' ') + QString::number(m_swapMb) + QLatin1Char(' ') + QString::number(storeKept());
}

/*
 * THE KEYS kinstall-core's conf.c reads, and only those: an unknown key is
 * named on kinstall's standard error and installs that setting's default.
 * `keymap` is left out on purpose, so the backend derives the console's map
 * from the XKB layout. `reboot = 0`: the Done page offers the restart, and an
 * install that rebooted by itself would take the page with it.
 */
QString Answers::toText() const
{
    QString t;
    /* A repair is these keys alone: it names a system that is there, and
     * nothing an install would put on a disk. */
    if (m_plan == QLatin1String("repair")) {
        t += line("plan", m_plan);
        t += line("repair", m_repair.join(QLatin1Char(' ')));
        t += line("root", m_root);
        t += line("luks_passphrase", m_luksPassphrase);
        if (m_repair.contains(QLatin1String("password"))) {
            t += line("username", m_username);
            t += line("password", m_password);
        }
        t += line("reboot", flag(false));
        return t;
    }
    t += line("timezone", QStringLiteral(":/etc/localtime"));
    t += line("timezone_label", m_timezone);
    t += line("xkb_layout", m_xkbLayout);
    t += line("xkb_variant", m_xkbVariant);
    t += line("disk", m_disk);
    t += line("plan", m_plan == QLatin1String("reuse") || m_plan == QLatin1String("beside") ? m_plan : QStringLiteral("wipe"));
    if (m_plan == QLatin1String("reuse")) {
        t += line("esp", m_esp);
        t += line("root", m_root);
    }
    t += line("format_esp", flag(m_formatEsp));
    t += line("fstype", m_fstype);
    t += line("swap", m_swap);
    t += line("swap_mb", QString::number(m_swapMb));
    t += line("lvm", flag(m_lvm));
    t += line("luks", flag(m_luks));
    if (m_luks) {
        t += line("luks_passphrase", m_luksPassphrase);
        t += line("luks_console_ack", flag(m_luksConsoleAck));
    }
    t += line("hostname", m_hostname);
    t += line("oem", flag(m_oem));
    if (!m_oem) {
        t += line("username", m_username);
        t += line("fullname", m_fullname);
        t += line("password", m_password);
        t += line("admin", flag(m_admin));
        t += line("autologin", m_autologin && m_luks ? QStringLiteral("yes") : QStringLiteral("no"));
        t += line("autologin_lock", flag(m_autologinLock));
    }
    t += line("root_locked", flag(m_rootLocked));
    if (!m_rootLocked) {
        t += line("root_password", m_rootPassword);
    }
    t += line("theme", m_theme);
    t += line("desk", m_desk);
    t += line("alien_apps", flag(m_alienApps));
    t += line("apps", m_apps.isEmpty() ? QStringLiteral("none") : m_apps.join(QLatin1Char(' ')));
    t += line("groups", m_groups.isEmpty() ? QStringLiteral("none") : m_groups.join(QLatin1Char(' ')));
    t += line("ports", m_ports.isEmpty() ? QStringLiteral("none") : m_ports.join(QLatin1Char(' ')));
    t += line("reboot", QStringLiteral("0"));
    return t;
}

bool Answers::fitsAnswerFile(const QString &value)
{
    if (value.contains(QLatin1Char('\n')) || value.contains(QLatin1Char('\r'))) {
        return false;
    }
    return value.isEmpty() || (!value.front().isSpace() && !value.back().isSpace());
}

/* conf.c's ki_name_ok: lowercase letters, digits, `-` and `_`, starting
 * with a letter or `_`, at most 32. A leading `-` would be read as an option
 * by every tool the name is handed to. */
bool Answers::usernameOk(const QString &name)
{
    static const QRegularExpression re(QStringLiteral("^[a-z_][a-z0-9_-]{0,31}$"));
    return re.match(name).hasMatch();
}

/* conf.c's ki_host_ok: an RFC 1123 label, letters, digits and `-`, neither
 * starting nor ending with `-`, at most 63. */
bool Answers::hostnameOk(const QString &name)
{
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9]([A-Za-z0-9-]{0,61}[A-Za-z0-9])?$"));
    return re.match(name).hasMatch();
}

bool Answers::usernameReserved(const QString &name) const
{
    return m_reserved.contains(name);
}

void Answers::setReservedNames(const QStringList &names)
{
    if (m_reserved != names) {
        m_reserved = names;
        Q_EMIT changed();
    }
}

bool Answers::secretFits(const QString &secret)
{
    return secret.toUtf8().size() <= 127;
}

bool Answers::fullnameFits(const QString &name)
{
    return name.toUtf8().size() <= 63;
}

bool Answers::fullnameOk(const QString &name)
{
    for (const QChar c : name) {
        if (c == QLatin1Char(':') || c.unicode() < 0x20 || c.unicode() == 0x7f) {
            return false;
        }
    }
    return true;
}

/* The first word of a full name, folded to what usernameOk accepts: "Ann
 * Lee" is `ann`, "José" is `jose`, "2pac" is `pac`. Empty when nothing
 * usable is left. */
QString Answers::suggestUsername(const QString &fullname)
{
    const QString first = fullname.trimmed().section(QLatin1Char(' '), 0, 0, QString::SectionSkipEmpty);
    QString out;
    for (const QChar c : first.normalized(QString::NormalizationForm_D)) {
        const QChar l = c.toLower();
        if ((l >= QLatin1Char('a') && l <= QLatin1Char('z')) || (l >= QLatin1Char('0') && l <= QLatin1Char('9'))
            || l == QLatin1Char('_') || l == QLatin1Char('-')) {
            out += l;
        }
    }
    while (!out.isEmpty() && (out.front().isDigit() || out.front() == QLatin1Char('-'))) {
        out.remove(0, 1);
    }
    out.truncate(32);
    return out;
}

void Answers::setPicks(const QVariantMap &picks)
{
    const QStringList groups = picks.value(QStringLiteral("groups")).toStringList();
    const QStringList ports = picks.value(QStringLiteral("ports")).toStringList();
    const QStringList apps = picks.value(QStringLiteral("apps")).toStringList();
    if (groups == m_groups && ports == m_ports && apps == m_apps) {
        return;
    }
    m_groups = groups;
    m_ports = ports;
    m_apps = apps;
    Q_EMIT changed();
}

}
