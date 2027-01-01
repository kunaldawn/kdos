/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   answers — what the pages collect, as kinstall's answer file
 *
 * Every page writes here and nothing else; the answer file is the one thing
 * handed to kinstall, on its standard input, for `--dump plan` and for the
 * install alike. So the summary shows exactly what will run: the backend
 * read the same text both times.
 */

#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace Kdos
{

class Answers : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Answers belong to the Backend")

    Q_PROPERTY(QString timezone MEMBER m_timezone NOTIFY changed)
    Q_PROPERTY(QString xkbLayout MEMBER m_xkbLayout NOTIFY changed)
    Q_PROPERTY(QString xkbVariant MEMBER m_xkbVariant NOTIFY changed)

    Q_PROPERTY(QString disk MEMBER m_disk NOTIFY changed)
    /* wipe, beside or reuse; Partition Manager's layouts are installed as reuse. */
    Q_PROPERTY(QString plan MEMBER m_plan NOTIFY changed)
    Q_PROPERTY(QString esp MEMBER m_esp NOTIFY changed)
    Q_PROPERTY(QString root MEMBER m_root NOTIFY changed)
    Q_PROPERTY(bool formatEsp MEMBER m_formatEsp NOTIFY changed)
    Q_PROPERTY(QString fstype MEMBER m_fstype NOTIFY changed)
    /* none, file or partition. */
    Q_PROPERTY(QString swap MEMBER m_swap NOTIFY changed)
    Q_PROPERTY(int swapMb MEMBER m_swapMb NOTIFY changed)
    Q_PROPERTY(bool lvm MEMBER m_lvm NOTIFY changed)
    Q_PROPERTY(bool luks MEMBER m_luks NOTIFY changed)
    Q_PROPERTY(QString luksPassphrase MEMBER m_luksPassphrase NOTIFY changed)
    /* `luks_console_ack`: the person has said the passphrase can be typed
     * at the boot prompt, which kinstall asks for when the console keymap
     * types a character of it differently (Backend::consoleMisses). */
    Q_PROPERTY(bool luksConsoleAck MEMBER m_luksConsoleAck NOTIFY changed)

    Q_PROPERTY(QString hostname MEMBER m_hostname NOTIFY changed)
    Q_PROPERTY(bool oem MEMBER m_oem NOTIFY changed)
    Q_PROPERTY(QString fullname MEMBER m_fullname NOTIFY changed)
    Q_PROPERTY(QString username MEMBER m_username NOTIFY changed)
    Q_PROPERTY(QString password MEMBER m_password NOTIFY changed)
    Q_PROPERTY(bool admin MEMBER m_admin NOTIFY changed)
    Q_PROPERTY(bool rootLocked MEMBER m_rootLocked NOTIFY changed)
    Q_PROPERTY(QString rootPassword MEMBER m_rootPassword NOTIFY changed)
    Q_PROPERTY(bool autologin MEMBER m_autologin NOTIFY changed)
    Q_PROPERTY(bool autologinLock MEMBER m_autologinLock NOTIFY changed)

    Q_PROPERTY(QString theme MEMBER m_theme NOTIFY changed)
    Q_PROPERTY(QString desk MEMBER m_desk NOTIFY changed)
    Q_PROPERTY(bool alienApps MEMBER m_alienApps NOTIFY changed)
    /* Boxed group ids and catalogue app ids (app.gimp): `apps =`. */
    Q_PROPERTY(QStringList apps MEMBER m_apps NOTIFY changed)
    /* Native group ids, from /ports/groups: `groups =`. */
    Q_PROPERTY(QStringList groups MEMBER m_groups NOTIFY changed)
    /* Single native ports, outside any group picked whole: `ports =`. */
    Q_PROPERTY(QStringList ports MEMBER m_ports NOTIFY changed)
    /* What a repair does (`plan = repair`): any of boot, check, password. */
    Q_PROPERTY(QStringList repair MEMBER m_repair NOTIFY changed)
    /* storeUndecided(), for the Disk page. */
    Q_PROPERTY(bool storeUndecided READ storeUndecided NOTIFY changed)

public:
    explicit Answers(QObject *parent = nullptr);

    /* The answer file. Secrets are in it: it is only ever written to a
     * pipe, never to disk. */
    QString toText() const;

    /* A value an answer file can carry: no line break, and no space at
     * either end, which the backend's parser trims off. */
    Q_INVOKABLE static bool fitsAnswerFile(const QString &value);
    /* The user name the backend accepts for a full name, as a suggestion. */
    Q_INVOKABLE static QString suggestUsername(const QString &fullname);
    Q_INVOKABLE static bool usernameOk(const QString &name);
    Q_INVOKABLE static bool hostnameOk(const QString &name);
    /* conf.c's ki_fullname_ok: passwd's GECOS field holds no ':' and no
     * control character. */
    Q_INVOKABLE static bool fullnameOk(const QString &name);
    /* kinstall-core's limits (KI_SECRET_MAX and KI_FULLNAME_MAX), in bytes
     * of UTF-8: a password or the passphrase at most 127, a full name at
     * most 63. A longer value is refused by the backend, never cut, so a
     * page refuses it first and says so. */
    Q_INVOKABLE static bool secretFits(const QString &secret);
    Q_INVOKABLE static bool fullnameFits(const QString &name);
    /* One of the accounts the image carries, which the answers check
     * refuses. The list is kinstall's own (`--dump look`'s
     * `reserved_names`), handed over by Backend, so the page and the
     * backend cannot disagree. */
    Q_INVOKABLE bool usernameReserved(const QString &name) const;
    void setReservedNames(const QStringList &names);

    /* The application tree's picks (AppTreeModel::picks()) as `groups`,
     * `ports` and `apps`, each list replaced whole; Backend hands over
     * every change of them, and nothing else sets the three. */
    void setPicks(const QVariantMap &picks);

    QString disk() const { return m_disk; }
    QString plan() const { return m_plan; }
    QString xkbLayout() const { return m_xkbLayout; }
    QString xkbVariant() const { return m_xkbVariant; }
    bool oem() const { return m_oem; }
    /* conf.c's ki_store_kept(): the live box store is copied only with the
     * alien app library wanted, no OEM install and the account named kdos,
     * the home every box in it was made for. */
    bool storeKept() const;
    /* Whether the live box store is kept still waits on the account's
     * name: the alien app library wanted, no OEM install, and no name yet.
     * The Disk page comes before the Account page, so its probe sizes the
     * disk without the store, and the page says the store would add to it. */
    bool storeUndecided() const;
    /* The answers kinstall's probe sizes a disk by: the swap and
     * storeKept(). The Account page comes after the Disk page, so a name
     * or an OEM choice made there changes the key, and the probe runs
     * again; a key without them keeps the Disk page's fit and A/B offer at
     * a size the Summary's check does not use. */
    QString probeKey() const;

Q_SIGNALS:
    void changed();

private:
    QString m_timezone = QStringLiteral("UTC");
    QString m_xkbLayout = QStringLiteral("us");
    QString m_xkbVariant;
    QString m_disk;
    QString m_plan = QStringLiteral("wipe");
    QStringList m_repair;
    QString m_esp;
    QString m_root;
    bool m_formatEsp = true;
    QString m_fstype = QStringLiteral("ext4");
    QString m_swap = QStringLiteral("file");
    int m_swapMb = 4096;
    bool m_lvm = true;
    bool m_luks = false;
    QString m_luksPassphrase;
    bool m_luksConsoleAck = false;
    QString m_hostname = QStringLiteral("kdos");
    bool m_oem = false;
    QString m_fullname;
    QString m_username;
    QString m_password;
    bool m_admin = true;
    bool m_rootLocked = true;
    QString m_rootPassword;
    bool m_autologin = false;
    bool m_autologinLock = true;
    QString m_theme = QStringLiteral("bone");
    QString m_desk = QStringLiteral("kdos");
    bool m_alienApps = true;
    QStringList m_apps;
    QStringList m_groups;
    QStringList m_ports;
    QStringList m_reserved;
};

}
