## About

sysklogd provides `syslogd`, the [system log]{.idx} daemon. A daemon is a program that runs in the
background, and this one collects the messages that programs and the kernel report, so that you
can read afterwards what happened on the machine.

It receives the messages programs send to `/dev/log`. It reads the kernel's own messages itself,
so there is no separate `klogd`. It writes them all to files under `/var/log`, as
`/etc/syslog.conf` says. It is KDOS's replacement for journald (see
[No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).

`/etc/init.d/22_syslog.sh` starts it at boot under the `ksvc` supervisor, before the network
comes up, with these options:

- `-F` keeps it in the foreground, where the supervisor can watch it.
- `-T` stamps every line with `syslogd`'s own local time. musl's `syslog()` writes its timestamp
  in UTC, so in any other time zone a program's lines would sit an offset away from the kernel's.
- `-l`, passed only on a boot without `quiet` on the kernel command line, keeps the kernel's
  console logging on. `syslogd` otherwise turns it off when it opens the kernel log, and a verbose
  boot would go silent on the screen.
- `-P /run/syslogd/syslogd.pid` keeps its own pid file (a file holding the daemon's process
  number) beside its cache rather than loose in `/run`. The supervisor keeps the service's process
  id in `/run/kdos-svc.syslogd.pid`.
- `-8` writes the bytes 0x80 to 0x9F as they arrive. Without it `syslogd` writes each as `M-`
  followed by the byte with its top bit cleared, in caret notation (0x94 becomes `M-^T`). Those
  are the bytes that follow the first byte of most UTF-8 punctuation. An em dash would leave its
  first byte alone in the file, the file would stop being valid UTF-8, and `grep` would report
  `binary file matches` for the whole of `/var/log/messages`.

The script also sets who may read the logs. It makes `/var/log/auth.log`, `/var/log/kern.log` and
`/var/log/messages` owned by `root:wheel`, mode 0640, before `syslogd` opens them. Left alone,
`syslogd` creates a missing file 0644, readable by every account. The group read lets an
administrator's KSystemLog, which runs as that person, open them. An account outside `wheel` reads
none of them.

Which messages go to which file is in
[Logs](../../../../docs/kdos/02-user-guide/administration.md#logs).

## Flags

- `--runstatedir=/run` — Sets where `syslogd` writes its cache, `syslogd.cache`, and its pid file,
  `syslogd.pid`, when `-P` names no other. The default is `$localstatedir/run`, `/var/run`, which
  on KDOS is a link to `/run`, so the switch names the directory the files actually land in.
- `--without-systemd` — Installs no systemd service file. KDOS has no systemd.
- `--without-logger` — Builds no `logger` of sysklogd's own. The [util-linux](#port-util-linux)
  port installs `/usr/bin/logger`, and the two would claim the same path.
- `-g0` — Tells the compiler to write no debugging information. `build.sh` appends it to `CFLAGS`
  to cancel the `-gdwarf-4` that `src/Makefile.am` puts in `AM_CFLAGS`. automake places
  `AM_CFLAGS` ahead of `CFLAGS` on the compile line, so `-g0` comes last and wins, and `syslogd`
  and `libsyslog` carry no DWARF, the format debugging information is stored in (see
  [Debug information](../../../../docs/kdos/05-developer/writing-ports.md#debug-information)).

## Notes

The recipe writes `/etc/syslog.conf` itself, and its comments are what a reader of the installed
file sees. These rules are the ones to know before you edit it:

- **Rotation.** Rotating a log means putting the full file aside under another name and starting
  an empty one. It is set for every file by the global `rotate_size` and `rotate_count`
  directives. A setting for one file is the action option `;rotate=SIZE:COUNT` after its path. A
  line that starts with the path, such as `/var/log/messages rotate_size=1M`, puts it where a
  `facility.priority` selector belongs, and `syslogd` reports `unknown priority name ""` for that
  line. Each file rotates at 1 MB and keeps six old copies (`.0`, then `.1.gz` to `.5.gz`:
  `rotate_count 5` counts the compressed ones), so no `logrotate` job exists. On the live medium
  `/var/log` is in RAM, and an unbounded log would use up memory.
- **The group after a rotation.** `notify /usr/libexec/sysklogd/rotated` runs that script, which
  the recipe writes, with a file's path after each rotation. `syslogd` recreates a rotated file
  with the old one's mode but as `root:root`. Without the script the three files above would lose
  their `wheel` group at the first rotation, and KSystemLog could read them only until then. The
  script touches those three paths alone.
- **The network.** `secure_mode 2` opens no network socket at all. Without it, and with no
  `listen` line, `syslogd` opens UDP port 514 and writes any host's messages into these files.
  `secure_mode 1` stops the listening but keeps forwarding to a remote `@host` action.
