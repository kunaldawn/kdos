## About
D-Bus is the message bus that system services and desktop programs talk over. This port is
`dbus-daemon`, the client library [libdbus]{.idx} and the command-line tools. The system bus starts
from `40_dbus.sh`; each user has one
[session bus](../../../../docs/kdos/03-architecture/session.md#the-session-message-bus).

## Flags
- `--libexecdir=/usr/lib/$name` — Put `dbus-daemon-launch-helper` where `postinstall.sh` and
  `kdos doctor` look for it.
- `-D x11_autolaunch=disabled` — Keep libX11 out of libdbus. The session starts its own bus.
- `-D xml_docs=enabled` — Build the manual pages, and stop if the DocBook stylesheets are missing.
- `-D apparmor=disabled`, `-D selinux=disabled`, `-D libaudit=disabled` — None of these libraries is
  a port.
- `-D modular_tests=disabled` — Build none of the GLib-based tests.
- `-D qt_help=disabled`, `-D ducktype_docs=disabled` — Build no Qt help file or Mallard pages.

## Notes
kpkg installs every file `root:root`. `postinstall.sh` sets `dbus-daemon-launch-helper` back to
`root:messagebus`, mode 4110. Without that, the bus starts no root service on demand.

`40_dbus.sh` passes `--nopidfile`. The daemon leaves its pid file behind on SIGTERM and refuses to
start while one exists, so every restart would fail.

Some clients, [basu](#port-basu) among them, have `/var/run/dbus/system_bus_socket` compiled in.
They find the bus only because `/var/run` is a link to `/run`.

Ship no `/var/lib/dbus/machine-id`: every machine would have the same id. `40_dbus.sh` creates it.
