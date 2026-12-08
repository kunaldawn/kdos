# Logs

A log is a file where a program writes down what it did and what went wrong. When something on a
KDOS machine fails, the reason is usually in one of them. This page is for anyone tracking down
such a failure. It lists where each kind of message goes, how to read and follow it, how to change
where messages go, and which file to read for a given failure. Every command on this page runs on
a running KDOS machine.

KDOS keeps two kinds of log:

- The [system log]{.idx} is the shared record that programs and the kernel send their messages
  to. [`syslogd`]{.idx}, from sysklogd, collects those messages and writes them into files under
  `/var/log`.
- A few files under `/run` keep what the system log cannot:
  - what each [service script]{.idx} printed at boot (a service script is one of the
    `/etc/init.d` scripts that start the system's services);
  - each supervised daemon's recent output (a daemon is a program that runs in the background,
    and a supervised one is started and watched by the supervisor, `ksvc`);
  - the boot-time filesystem check.

## Installation

Nothing here needs installing by hand. These pieces provide logging, and each is already on the
system:

- [sysklogd](#port-sysklogd) installs `syslogd` and its configuration, [`/etc/syslog.conf`]{.idx}.
  It is built without its own [`logger`]{.idx}.
- [`/etc/init.d/22_syslog.sh`]{.idx}, from the base filesystem, starts `syslogd` under the
  supervisor as the service `syslog`. It runs before the network comes up.
- [`/etc/init.d/20_dmesg.sh`]{.idx} sets the kernel's console log level, which decides how urgent a
  kernel message has to be before it is printed on the console.
- `ksvc`, from [kdos-tools](#port-kdos-tools), copies every supervised daemon's output into the
  system log and into a file of its own under `/run`.
- [util-linux](#port-util-linux) installs these commands, which this page uses:
  - `logger`, which writes a message into the system log;
  - [`dmesg`]{.idx}, which reads the kernel's ring buffer, a fixed-size area of memory where the
    kernel keeps its own messages and overwrites the oldest when it is full;
  - [`last`]{.idx}, which reads the login records. [utmps](#port-utmps) keeps those records.

The services `syslog` and `dmesg` are enabled on every image.

How long a log lasts depends on where the system runs from:

- **On the live medium**, `/var/log` is in the overlay's upper layer. An overlay is a filesystem
  that stacks a writable layer over a read-only one, and the upper layer is the writable one,
  which holds every change. That layer is memory unless a persistence store exists
  (`kdos persist`), so the log of a live session is gone at power-off.
- **On an installed system**, the log is on the root filesystem and survives a reboot. The
  installer copies no file under `/var/log` to the disk, so an installed system's log and its
  `last` record begin at its first boot.
- **On both**, `/run` is a tmpfs, a filesystem held in memory, so everything under it is gone at
  every reboot.

## Configuration

### /etc/syslog.conf

This file tells `syslogd` which messages go to which file. The [sysklogd](#port-sysklogd) port's
`build.sh` writes the file:

<!-- kfs:include ports/core/base/sysklogd/build.sh lines=26-61 pin=b49e8f01ea04 -->

Each rule has two parts. The first is a selector, `facility.level`: the facility is the kind of
sender, and the level is how urgent the message is. The second is a destination. A `-` before a
path writes without syncing after every message. Syncing is forcing data that has been written
out of memory and onto the disk.

The routing, the rotation and `secure_mode` are described in
[Logs](../../kdos/02-user-guide/administration.md#logs).

`notify` runs the script the recipe writes after it, `/usr/libexec/sysklogd/rotated`, with the
path of each file just rotated. `syslogd` recreates a rotated file as `root:root`. The script
gives the three files that `22_syslog.sh` makes `root:wheel` 0640 that owner and mode again.

`syslog.conf(5)`, installed by the port, is the reference for every directive, `include` among
them.

### /etc/init.d/22_syslog.sh

This service script starts `syslogd`:

<!-- kfs:include fs/etc/init.d/22_syslog.sh -->

### /etc/init.d/20_dmesg.sh

This service script sets how much the kernel prints on the console:

<!-- kfs:include fs/etc/init.d/20_dmesg.sh -->

What the console shows depends on whether the kernel command line carries the word `quiet`. The
kernel command line is the list of options the boot loader hands the kernel when it starts it:

- **With `quiet`** (every entry that boots to the desktop), `20_dmesg.sh` sets level 3. The
  console then shows only the kernel's messages more urgent than an error: critical, alert and
  emergency. `22_syslog.sh` then starts `syslogd`, which lowers the level further. When `syslogd`
  opens the kernel's log it turns the kernel's console logging off, which leaves the level at 1,
  emergencies only, for as long as it runs. The output of `cat /proc/sys/kernel/printk` starts
  with `1`.
- **Without `quiet`** (the verbose and single-user entries), `20_dmesg.sh` leaves the level the
  `loglevel=` word set. `22_syslog.sh` starts `syslogd -l`, which keeps the kernel's console
  logging on. The output of `cat /proc/sys/kernel/printk` starts with `7`.

Either way every message still reaches the ring buffer and the system log.

### Where each kind of message goes

Use this table to find the file for the message you are looking for. The last column says how
long the file is kept.

| Message | File | Kept |
|:--|:--|:--|
| Everything but authentication | [`/var/log/messages`]{.idx} (`root:wheel`, mode 0640, set by `22_syslog.sh` before `syslogd` starts and by `/usr/libexec/sysklogd/rotated` after each rotation) | Rotated by size, as `rotate_size` and `rotate_count` say; older copies gzipped |
| Logins, `sudo`, polkit, other authentication | `/var/log/auth.log` (`root:wheel`, mode 0640, the same way) | The same |
| The kernel | [`/var/log/kern.log`]{.idx} (`root:wheel`, mode 0640, the same way), and `dmesg` | The same; the ring buffer until it wraps |
| The `cron` facility | `/var/log/cron`; nothing on the image logs there | The same |
| A service script's output at boot | `/run/kdos-init.<service>.log` | Until reboot |
| A supervised daemon's output | `/run/kdos-svc.<name>.log` (root only, mode 0640), and the system log tagged `<name>` | 64 KiB, one `.old` beside it |
| The boot-time check of non-root filesystems | `/run/kdos-fsck.log`, when it reported anything | Until reboot |
| A console's `kdos-getty` | `/run/kdos-getty.<tty>.log` | Until reboot |
| SDDM and the greeter | `/var/log/sddm.log` | The first start of each boot moves the last boot's to `sddm.log.old` |
| The Plasma session: KWin, plasmashell and everything the session starts | `~/.local/share/sddm/wayland-session.log` | Each login replaces it |
| A user's own services: the session bus, PipeWire, the user timers | `$XDG_RUNTIME_DIR/ksvc/kdos-svc.<name>.log`, and the system log | Until the user's last logout |
| The installer | [`/var/log/kinstall.log`]{.idx} on the system it ran from, root only; the copy to the installed system leaves it out | Appended to by every run |
| Logins, logouts, boots | [`/var/log/wtmp`]{.idx}, read by `last` | Appended |

Two placeholders appear in the table:

- `<service>` is the script's name without its number and `.sh`, such as `chrony`.
- `<name>` is the name the script gave the supervisor, such as `chronyd`.

The two differ for some services; see [Services](services.md#a-service-script). The `/run` files
are listed in
[/run/ — system runtime](../../kdos/06-reference/filesystem-and-ipc.md#run--system-runtime).

A supervised daemon that wrote to the system log itself and copied each line to its standard
error would reach the log twice, so each is set to one of the two. Two examples:

- ModemManager writes to standard output and is logged under `ModemManager`.
- `dbus-daemon` runs with `--syslog-only`, and its lines carry the tag `dbus-daemon`.
  `/run/kdos-svc.dbus.log` holds only what the services the bus starts print.

## Usage

Many of the commands below start with `sudo`, which runs a command as root, the administrator
account. As the table above shows, `/var/log/messages`, `/var/log/auth.log` and
`/var/log/kern.log` are readable only by root and the `wheel` group, whose members may use
`sudo`, and the `/run/kdos-svc.<name>.log` files only by root.

### Reading the system log

1. Page through it with `less`, or follow it with `tail -f`, which prints each message as it
   arrives:

   ```bash
   sudo less /var/log/messages
   sudo tail -f /var/log/messages
   ```

2. Pick out one daemon with `grep`, which prints only the lines that contain the text you give
   it. Each supervised daemon's lines carry its name as the tag:

   ```bash
   sudo grep 'kdos-powerd' /var/log/messages
   ```

   A line carries the time, the host name, the tag and the message:
   `Oct 21 19:10:29 kdos kdos-powerd: [KDOS] (kdos-powerd) Starting: /usr/sbin/kdos-powerd`.

   Two of `syslogd`'s options shape these lines:

   - `syslogd` runs with `-8`, so a message in UTF-8, such as `kdos-oomd`'s kill line with its
     `—`, is written as it was sent and the file stays text. ASCII control characters in a message
     are still written as `^x`.
   - It runs with `-T` too, so the time is the machine's local time when the line was logged, not
     the sender's own stamp, which musl's `syslog()` writes in UTC.

3. Authentication is kept apart, in a file of its own. This command prints its last 50 lines:

   ```bash
   sudo tail -n 50 /var/log/auth.log
   ```

4. The older copies sit beside each file. `messages.0` is the most recent, and the ones before it
   are compressed, `messages.1.gz` onwards. The first command lists them, and the second
   decompresses one and pages through it:

   ```bash
   ls -l /var/log
   sudo zcat /var/log/messages.1.gz | less
   ```

### Reading what a boot printed

1. Find the service scripts' logs from this boot:

   ```bash
   ls /run/kdos-init.*.log
   ```

2. Read one:

   ```bash
   cat /run/kdos-init.networkmanager.log
   ```

3. Read a supervised daemon's own output. This file stays readable before `syslogd` starts and
   while it restarts:

   ```bash
   sudo cat /run/kdos-svc.NetworkManager.log
   ```

### Reading the kernel's messages

The first command prints the kernel's ring buffer. The second prints only its errors and warnings:

```bash
sudo dmesg
sudo dmesg --level=err,warn
```

The ring buffer holds messages from before `syslogd` started. Reading it takes root, because the
kernel is built with `CONFIG_SECURITY_DMESG_RESTRICT`, which sets `kernel.dmesg_restrict` to 1;
`/etc/sysctl.conf` leaves it there.

The kernel's messages are also in `/var/log/kern.log` and `/var/log/messages`. Only root and the
`wheel` group read those two files, for the same reason: an account that `dmesg` refuses must not
find the kernel's lines there instead. `wheel` may read them through `sudo` anyway, and the group
read lets an administrator's KSystemLog, KDE's log viewer, open them.

### Writing a message

You can add a line to the system log from a script or a shell, with a tag of your choosing:

```bash
logger -t backup "finished, 4 GB written"
```

The line lands in `/var/log/messages` with the tag `backup`.

### Reading the login records

These commands read the records of logins and boots:

```bash
last
who -b
who -r
```

`last` reads `/var/log/wtmp`, which the `wtmpd` service appends to. `who -b` shows the last boot
and `who -r` the current runlevel; both ask `utmpd`. See
[Login records](../../kdos/03-architecture/boot-and-init.md#login-records).

### Changing where messages go

1. Edit `/etc/syslog.conf` as root. To keep a daemon's messages in a file of their own as well,
   add a program filter at the end of the file. A program filter is a `!` line naming the tag,
   followed by the rules for that program:

   ```text
   !kdos-powerd
   *.*                                     -/var/log/powerd.log
   ```

   The filter applies to the rules after it, so the lines above it still send the same messages
   to `/var/log/messages`. `syslog.conf(5)` describes program, host and property filters.
2. Restart the logger so that it reads the edited file:

   ```bash
   sudo service restart syslog
   ```

3. Check the result with `logger` as above.

## Tips

- `kpkg check sysklogd` reports an edited `/etc/syslog.conf` as a `config` line, which does not
  count as a fault; see [Checking an installed root](../../kdos/03-architecture/packaging.md#checking-an-installed-root).
- `syslogd` rotates its files itself, by the `rotate_size` and `rotate_count` lines. There is no
  `logrotate` job to configure.
- `syslogd` listens on no network socket (`secure_mode 2`). To forward to another host, set
  `secure_mode 1` and add an `@host` destination; it still accepts nothing from the network.
- The periodic jobs do not log to the `cron` facility, so their output is not in `/var/log/cron`.
  It is under the tag `kdos-timer-NAME`. See [Timers](timers.md).

## Troubleshooting

**A service failed at boot.** Read `/run/kdos-init.<service>.log` first, then
`/run/kdos-svc.<name>.log` for a supervised daemon.
[When a boot stops](../../kdos/03-architecture/boot-and-init.md#when-a-boot-stops) maps every boot
stage to the file that explains it.

**`/var/log/messages` is missing or stops growing.** `syslogd` is not running. The first command
below asks whether the service is running, and the second prints what `syslogd` itself reported:

```bash
service status syslog
sudo cat /run/kdos-svc.syslogd.log
```

Start it with `sudo service start syslog`. Messages sent while it was down are not in the log, but
each supervised daemon's `/run/kdos-svc.<name>.log` still holds its recent output.

**The console shows kernel messages over the login prompt.** The console level was raised. Lower it
again to the level a running `syslogd` keeps:

```bash
sudo dmesg -n 1
```

**The splash shows `fsck: errors left uncorrected, see /run/kdos-fsck.log`.** A filesystem in
`/etc/fstab`, other than the root, has errors the automatic check did not repair, and it was
mounted anyway. Read the file, then check the filesystem while it is unmounted; see
[Checking a filesystem by hand](filesystems-and-fstab.md#checking-a-filesystem-by-hand).

**The desktop crashed or never appeared.** Log in on `tty2`, the text console that `Ctrl+Alt+F2`
reaches, and read two logs: the session's, which lives in the desktop user's home, and SDDM's.
Each command prints the last 40 lines:

```bash
tail -n 40 ~/.local/share/sddm/wayland-session.log
sudo tail -n 40 /var/log/sddm.log
```

See [Desktop troubleshooting](desktop-troubleshooting.md).

## Known gaps

[Known gaps](../../kdos/06-reference/known-gaps.md) lists nothing for this topic.

## See also

- [Logs](../../kdos/02-user-guide/administration.md#logs): the routing and the rotation
- [Supervision and logging](../../kdos/04-programs/daemons.md#supervision-and-logging): how a daemon's output reaches syslog and `/run`
- [When a boot stops](../../kdos/03-architecture/boot-and-init.md#when-a-boot-stops): which file to read for each boot stage
- [/run/ — system runtime](../../kdos/06-reference/filesystem-and-ipc.md#run--system-runtime): every runtime file
- [Services](services.md), [Timers](timers.md), [Init and runlevels](init-and-runlevels.md),
  [The initramfs and the rescue shell](initramfs-and-rescue.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 388.* Previous: [387. Timers](timers.md) · [Contents](../README.md) · Next: [389. Modules and sysctl](modules-and-sysctl.md)
