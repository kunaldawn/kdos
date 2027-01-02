# Logs

Almost everything a KDOS machine has to say is in `/var/log/messages`. This is the
[system log]{.idx}, which [`syslogd`]{.idx} writes. What a [service script]{.idx} printed at boot, and
what a daemon printed lately, is under `/run`, which is empty again after a restart.

## Installation

Logging is on in every image. The parts are:

- [sysklogd](#port-sysklogd): `syslogd` and [`/etc/syslog.conf`]{.idx}, run by the service `syslog`
  ([`22_syslog.sh`]{.idx term="/etc/init.d/22_syslog.sh"})
- [util-linux](#port-util-linux): [`logger`]{.idx}, [`dmesg`]{.idx} and [`last`]{.idx}
- [utmps](#port-utmps): the login records

On an installed system the logs in `/var/log` survive a restart. On the live medium they are lost at
power-off without [persistence](live-persistence.md), and the installer does not copy them.

## Configuration

### /etc/syslog.conf

The left column selects messages by sender and urgency, and the right one names the file:

<!-- kfs:include ports/core/base/sysklogd/build.sh lines=27-62 pin=b49e8f01ea04 -->

`syslogd` closes each file at 1 MB and keeps six older ones: `messages.0`, then `messages.1.gz` to
`messages.5.gz`. There is no `logrotate` to set up. `man syslog.conf` has every directive.

### /etc/init.d/20_dmesg.sh

This decides what the kernel prints on the console. An ordinary boot has the word `quiet` on its
command line, and shows emergencies only. The verbose and single-user menu entries do not have it,
and show everything. The log gets every message in both cases.

### Where each kind of message goes

| File | Holds |
|:--|:--|
| [`/var/log/messages`]{.idx} | Everything but logins |
| `/var/log/auth.log` | Logins, `sudo` and polkit |
| [`/var/log/kern.log`]{.idx} | The kernel |
| `/var/log/cron` | Crontab jobs and their output. [Timers](timers.md) are in `messages`, as `kdos-timer-NAME` |
| [`/var/log/wtmp`]{.idx} | Logins, logouts and boots, read by `last` |
| `/var/log/sddm.log` | The login screen. The last boot's is `sddm.log.old` |
| `~/.local/share/sddm/wayland-session.log` | Your desktop session. Each login replaces it |
| [`/var/log/kinstall.log`]{.idx} | The installer, on the system it ran from |
| `/run/kdos-init.<service>.log` | What a service's script printed at boot |
| `/run/kdos-svc.<name>.log` | A daemon's recent output: 64 KiB, and one `.old` beside it |
| `/run/kdos-fsck.log` | The disk check at boot, when it found something |
| `/run/kdos-getty.<tty>.log` | A text console's start |
| `$XDG_RUNTIME_DIR/ksvc/kdos-svc.<name>.log` | Your own services, until your last logout |

`<service>` is the script's name, such as `chrony`, and `<name>` the supervisor's, such as `chronyd`;
see [Services](services.md#a-service-script).

Only root and `wheel` can read `messages`, `auth.log` and `kern.log`, and only root the
`/run/kdos-svc` files.

## Usage

### Reading the system log

```bash
sudo less /var/log/messages
sudo tail -f /var/log/messages                # as it is written
sudo grep kdos-powerd /var/log/messages       # one daemon, by its name
sudo zless /var/log/messages.1.gz             # an older file
```

A line holds the time, the host name, the daemon and the message. The time is local.

KSystemLog opens the same files in a window for a member of `wheel`.

### Reading what a boot printed

```bash
ls /run/kdos-init.*.log
cat /run/kdos-init.networkmanager.log
sudo cat /run/kdos-svc.NetworkManager.log
```

### Reading the kernel's messages

```bash
sudo dmesg
sudo dmesg --level=err,warn
```

`dmesg` also has the messages from before `syslogd` started. It needs root on KDOS.

### Writing a message

```bash
logger -t backup "finished, 4 GB written"
```

### Reading the login records

```bash
last          # logins and boots
who -b        # the last boot
who -r        # the runlevel
```

### Changing where messages go

1. Edit `/etc/syslog.conf` as root. This, at the end of the file, gives one daemon a file of its own
   as well:

   ```text
   !kdos-powerd
   *.*                                     -/var/log/powerd.log
   ```

2. Restart the logger:

   ```bash
   sudo service restart syslog
   ```

To send messages to another machine, set `secure_mode 1` and add a line whose destination is `@host`.
`syslogd` still accepts nothing from the network.

## Tips

- `kpkg check sysklogd` reports your edit of `/etc/syslog.conf` as `config`, which is not a fault.

## Troubleshooting

**A service failed at boot.** Read `/run/kdos-init.<service>.log`, then `/run/kdos-svc.<name>.log`.
[When a boot stops](../../kdos/03-architecture/boot-and-init.md#when-a-boot-stops) names the file for
each stage of the boot.

**`/var/log/messages` is missing or stops growing.** `syslogd` is down. Messages sent meanwhile are
not in the log, but each daemon's file under `/run` still has its latest ones.

```bash
service status syslog
sudo cat /run/kdos-svc.syslogd.log
sudo service start syslog
```

**Kernel messages appear over the login prompt.** Run `sudo dmesg -n 1`.

**The boot screen shows `fsck: errors left uncorrected, see /run/kdos-fsck.log`.** A filesystem other
than the root has errors, and was mounted anyway. Read the file, then
[check the filesystem by hand](filesystems-and-fstab.md#checking-a-filesystem-by-hand).

**The desktop crashed or never appeared.** Press `Ctrl+Alt+F2`, log in, and read both logs. See
[Desktop troubleshooting](desktop-troubleshooting.md).

```bash
tail -n 40 ~/.local/share/sddm/wayland-session.log
sudo tail -n 40 /var/log/sddm.log
```

## Known gaps

[Known gaps](../../kdos/06-reference/known-gaps.md) lists nothing for this topic.

## See also

- [Logs](../../kdos/02-user-guide/administration.md#logs): the short guide
- [Supervision and logging](../../kdos/04-programs/daemons.md#supervision-and-logging): how a daemon's output is kept
- [/run/ — system runtime](../../kdos/06-reference/filesystem-and-ipc.md#run--system-runtime): every file there
- [Services](services.md), [Init and runlevels](init-and-runlevels.md), [The initramfs and the rescue shell](initramfs-and-rescue.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 394.* Previous: [393. Timers](timers.md) · [Contents](../README.md) · Next: [395. Modules and sysctl](modules-and-sysctl.md)
