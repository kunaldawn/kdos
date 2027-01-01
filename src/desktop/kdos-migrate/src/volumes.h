/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   volumes — the Windows volumes this machine has, and one of them open
 *
 * udev's database names the volumes, which any user may read; lsblk is no
 * use here, because KDOS's reads the devices themselves and shows a user no
 * filesystem at all. Opening one is
 * kdos-migrate-helper's, through pkexec: see the helper for why udisks does
 * not do, and for its exit statuses, which Problem mirrors.
 *
 * THE VOLUME IS OPEN WHILE THE HELPER'S STANDARD INPUT IS. close() closes
 * that pipe, and so does this program ending in any way at all, so no path
 * out of the assistant leaves a Windows volume mounted.
 *
 * A volume the session has mounted already is read where it is: the helper
 * refuses one, and nothing here writes to either.
 */

#pragma once

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QProcess>
#include <QString>

namespace Kdos
{

struct WinVolume {
    QString device; // the kernel's name, sda3
    QString label;
    QString model; // the disk's
    qint64 size = 0;
    bool bitlocker = false;
    QString mountPoint; // where the session has it mounted, or empty
};

/* The NTFS and BitLocker volumes in `udevadm info --export-db` output that a
 * person would look for files on: not the recovery, reserved and tool
 * partitions Windows makes beside its own, and not a locked volume that is
 * already open as another. `mounts` is /proc/self/mounts and `sysBlock` is
 * /sys/class/block, where sizes and holders are. */
QList<WinVolume> parseVolumes(const QByteArray &udevDb, const QByteArray &mounts, const QString &sysBlock);

/* A recovery key as cryptsetup reads it, eight groups of six digits with
 * hyphens, whatever separated them when it was typed; any other text, a
 * password, is returned as it is. */
QString bitlockerKey(const QString &typed);

class VolumeSession : public QObject
{
    Q_OBJECT

public:
    enum Problem {
        NoProblem,
        Failed,
        Usage,
        Locked, // BitLocker, and no key was given
        WrongKey,
        Busy, // mounted by somebody else
        NotWindows,
        Refused, // the person did not approve it, or may not
    };
    Q_ENUM(Problem)

    explicit VolumeSession(QObject *parent = nullptr);
    ~VolumeSession() override;

    void open(const QString &device, const QString &key);
    void close();
    [[nodiscard]] QString path() const;
    [[nodiscard]] bool busy() const;

    /* The command that runs the helper, the device appended to it: pkexec and
     * the installed helper, or a test's stand-in. */
    void setCommand(const QStringList &command);

Q_SIGNALS:
    void ready(const QString &path);
    void failed(Kdos::VolumeSession::Problem problem, const QString &detail);
    /* The helper ended while the volume was in use. */
    void lost();

private:
    void onFinished(int code, QProcess::ExitStatus status);
    void onOutput();

    QStringList m_command;
    QProcess *m_process = nullptr;
    QByteArray m_out;
    QString m_path;
};

}
