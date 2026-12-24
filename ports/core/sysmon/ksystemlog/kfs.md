## About

KSystemLog is a viewer for the machine's log files, the text files in which the system and its
services record what they do. It shows each kind in a tab of its own: the system log, the kernel
log, authentication, cron, daemons, ACPI, CUPS, Apache, Postfix and Samba. Lines are parsed into
date, host, process and message columns. You can filter and search them, and new lines appear as
syslogd writes them.

On KDOS the tabs read the files sysklogd writes: the system tab `/var/log/messages`, the kernel
tab what `dmesg` prints, authentication `/var/log/auth.log` and cron `/var/log/cron`. The paths,
and the tab the window opens on, come from `/usr/share/kdos/xdg/ksystemlogrc`. Upstream's
defaults are Debian's `/var/log/syslog` for the system and cron tabs and the journal as the first
tab, and KSystemLog hides a tab whose files are missing. Without that file the system and cron
tabs would be gone and the window would open on an empty log.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Build the handbook, through
  [kdoctools](#port-kdoctools). Upstream looks for kdoctools as optional, and this switch makes
  it required.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Journald=ON` — No journald mode. That mode reads the systemd
  journal through libsystemd, and KDOS has neither (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)). With the lookup
  refused, a stray `libsystemd` in the build root cannot turn the mode on.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Audit=ON` — No audit mode, which reads the kernel audit log
  through libaudit. libaudit is not a port and KDOS runs no auditd, the daemon that writes that
  log.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Patches

`no-substitute-uid.patch` takes `X-KDE-SubstituteUID=true` out of the desktop entry, so the menu
starts KSystemLog as the user. It is to be offered upstream as a merge request against
`system/ksystemlog`. With the key in place, KIO starts the program through `kdesu` as root.
`kdesu_stub` then clears `XDG_RUNTIME_DIR` and passes the Wayland socket's name as `DISPLAY`, so
on the Wayland session the root process reaches no display and aborts. There is no build option
for the key.

## Notes

Who can read which tab follows from the permissions on the log files. `/var/log/messages`,
`/var/log/kern.log` and `/var/log/auth.log` are `root:wheel`, mode 0640, from boot and after
every rotation (see [sysklogd](#port-sysklogd)): root writes them, members of the `wheel` group
read them, and nobody else can. An administrator is in `wheel`, so an administrator reads the
system and authentication tabs, and the window opens on the system tab.

The kernel tab shows what `dmesg` prints. That is restricted to root, so the tab stays empty. The
kernel's lines are also in the system tab, since `/var/log/messages` takes `kern.*`.

An account outside `wheel` reads only the cron tab, and the system tab reports that the file
cannot be read. The X.org and X session tabs look for an X server's logs, which this machine
never writes.
