## About

D-Bus is the message bus most Linux system services and desktop programs talk to each other over.
A message bus is a go-between: programs connect to it, and it carries requests and replies from
one to another. This port installs three things:

- `dbus-daemon`, the program that runs a bus;
- the reference [libdbus]{.idx} client library, which programs link to talk to a bus;
- the command-line tools (`dbus-send`, `dbus-monitor` and the rest).

KDOS runs two kinds of bus with it:

- The system bus is started at boot by `/etc/init.d/40_dbus.sh` and carries NetworkManager,
  polkit, ModemManager and the other root services.
- Each user's session runs one session bus at a fixed address in `$XDG_RUNTIME_DIR`, which boxed
  applications reach at the same path; see
  [The session message bus](../../../../docs/kdos/03-architecture/session.md#the-session-message-bus).

The build differs from a systemd distribution's in what it leaves out: no systemd integration, no
X11 autolaunch, no AppArmor or SELinux mediation and no audit logging.

The bus can start a root service on demand when a message arrives for it, which is called
activation. That still goes through `dbus-daemon-launch-helper`, the setuid helper the port's
`postinstall.sh` repairs. A setuid program runs with its owner's rights, here root's, whoever
starts it.

## Flags

- `--libexecdir=/usr/lib/$name` — Puts `dbus-daemon-launch-helper` in `/usr/lib/dbus/`. That is the
  path the system bus configuration names in `<servicehelper>`, and the one `postinstall.sh` and
  `kdos doctor` check.
- `-D x11_autolaunch=disabled` — Builds no X11 autolaunch. With it, libdbus links libX11, and a
  client with no session bus address can start a bus through the X display. KDOS has no X server
  on the login path, and the session starts its bus itself.
- `-D systemd=disabled` — Builds no systemd support, which upstream describes as `at_console`
  through systemd. KDOS has no systemd; see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd).
- `-D launchd=disabled`, `-D kqueue=disabled` — Leave out macOS launchd autolaunch and the BSD
  kqueue event loop, which do not apply on Linux. Each defaults to `auto`.
- `-D epoll=enabled`, `-D inotify=enabled` — Use epoll for the daemon's main loop and inotify to
  notice changed configuration and service files. Both are Linux kernel interfaces: epoll lets a
  program wait on many connections at once, and inotify reports changes to files. `enabled` makes
  configure fail if either is missing, where `auto` would quietly build without it.
- `-D apparmor=disabled`, `-D selinux=disabled`, `-D libaudit=disabled` — Build no AppArmor or
  SELinux mediation of bus messages and no audit logging. AppArmor and SELinux are kernel security
  systems that can decide which messages a program may send. None of libapparmor, libselinux or
  libaudit is a port.
- `-D qt_help=disabled`, `-D ducktype_docs=disabled`, `-D doxygen_docs=disabled` — Build none of
  the Qt help file, the Ducktype (Mallard) documentation or the Doxygen API reference.
- `-D modular_tests=disabled` — Builds none of the GLib-based regression tests.
- `-D xml_docs=enabled` — Builds the manual pages and HTML documentation from DocBook, an XML
  format for documentation, with `xsltproc`. What that needs comes from
  [libxslt](#port-libxslt), [docbook-xsl](#port-docbook-xsl) and
  [docbook-xml](#port-docbook-xml). `enabled` stops configure when the DocBook stylesheets cannot
  be found, where `auto` would build without the manual pages.
- `-D system_pid_file=/run/dbus/pid`, `-D system_socket=/run/dbus/system_bus_socket` — The
  system bus's pid file, which records the daemon's process id, and its listening socket, the
  file clients connect to. Both are written into `system.conf` and compiled into libdbus as the
  default system bus address. They are the paths meson derives from `--prefix=/usr` anyway.
  `40_dbus.sh` starts the bus with `--nopidfile`, so the pid file is never written. The reason is
  that `dbus-daemon` leaves the file behind when it exits on SIGTERM and will not start while it
  exists, which would make every restart by the supervisor or by `service restart dbus` fail.

## Notes

`rm -rf $PKG/run` removes the empty `/run/dbus` directory the install creates. `/run` is a tmpfs,
a file system held in memory, and it is created afresh at every boot, so nothing in a package can
live there. `40_dbus.sh` makes `/run/dbus` before it starts the daemon.

Some clients have the old address `unix:path=/var/run/dbus/system_bus_socket` compiled in, basu's
`sd_bus_open_system()` among them. The daemon listens under `/run`, and they reach it because
`/var/run` is a link to `/run`, made by `script/phases/10_bootstrap/000_file_system.sh`. A root
where `/var/run` is a real directory leaves every such client unable to find the system bus.

The machine id the bus needs, `/var/lib/dbus/machine-id`, is not in the package. An image that
carried one would give every machine the same id. `40_dbus.sh` creates it on first boot with
`dbus-uuidgen --ensure` and links `/etc/machine-id` to it.

[kpkg](../../../../docs/kdos/06-reference/glossary.md#kpkg), the KDOS package manager, installs
every file `root:root`, so the launch helper loses the `messagebus` group upstream's install gives
it. `postinstall.sh` sets it back, owner `root:messagebus` and mode `4110`. Without that, the bus
cannot start any activated root service; see
[setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries).
