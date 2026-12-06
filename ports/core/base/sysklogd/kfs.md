## About

sysklogd provides `syslogd`, the [system log]{.idx} daemon. It receives the messages programs send
to `/dev/log` and reads the kernel's own messages itself, so there is no separate `klogd`, and it
writes them to files under `/var/log` according to `/etc/syslog.conf`. It is KDOS's replacement
for journald (see
[No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).

`/etc/init.d/22_syslog.sh` starts it at boot under the `ksvc` supervisor, before the network
comes up, with three options:

- `-F` keeps it in the foreground, where the supervisor can watch it.
- `-P /run/syslogd/syslogd.pid` keeps its own pid file beside its cache rather than loose in
  `/run`. The supervisor keeps the service's process id in `/run/kdos-svc.syslogd.pid`.
- `-8` writes the bytes 0x80 to 0x9F as they arrive. Without it `syslogd` writes each as `M-`
  followed by the byte with its top bit cleared, in caret notation (0x94 becomes `M-^T`). Those
  are the bytes that follow the first byte of most UTF-8 punctuation, so an em dash leaves its
  first byte alone in the file, the file is no longer valid UTF-8, and `grep` reports
  `binary file matches` for the whole of `/var/log/messages`.

The script also makes `/var/log/auth.log`, `/var/log/kern.log` and `/var/log/messages` owned by
`root:wheel`, mode 0640, before `syslogd` opens them: `syslogd` creates a missing file 0644,
readable by every account. The group read lets an administrator's KSystemLog, which runs as that
person, open them; an account outside `wheel` reads none of them. Which messages go to which file
is in
[Logs](../../../../docs/kdos/02-user-guide/administration.md#logs).

## Flags

- `--runstatedir=/run` — Where `syslogd` writes its cache, `syslogd.cache`, and its pid file,
  `syslogd.pid`, when `-P` names no other. The default is `$localstatedir/run`, `/var/run`, which on KDOS is a link to
  `/run`, so the switch names the directory the files actually land in.
- `--without-systemd` — Installs no systemd service file. KDOS has no systemd.
- `--without-logger` — Builds no `logger` of sysklogd's own. The [util-linux](#port-util-linux)
  port installs `/usr/bin/logger`, and the two would claim the same path.

## Notes

The recipe writes `/etc/syslog.conf` itself, and its comments are what a reader of the installed
file sees. Two of its rules are easy to get wrong when editing it:

- Rotation is set for every file by the global `rotate_size` and `rotate_count` directives. A
  setting for one file is the action option `;rotate=SIZE:COUNT` after its path; a line that starts
  with the path, such as `/var/log/messages rotate_size=1M`, puts it where a `facility.priority`
  selector belongs, and `syslogd` reports `unknown priority name ""` for that line. Each file
  rotates at 1 MB and keeps six old copies (`.0`, then `.1.gz` to `.5.gz`: `rotate_count 5` counts
  the compressed ones), so no `logrotate` job exists; on the live medium `/var/log` is in RAM, and an unbounded log would
  use up memory.
- `notify /usr/libexec/sysklogd/rotated` runs that script, which the recipe writes, with a file's
  path after each rotation. `syslogd` recreates a rotated file with the old one's mode but as
  `root:root`, so without it the three files above would lose their `wheel` group at the first
  rotation and KSystemLog could read them only until then. The script touches those three paths
  alone.
- `secure_mode 2` opens no network socket at all. Without it, and with no `listen` line,
  `syslogd` opens UDP port 514 and writes any host's messages into these files; `secure_mode 1`
  stops the listening but keeps forwarding to a remote `@host` action.
