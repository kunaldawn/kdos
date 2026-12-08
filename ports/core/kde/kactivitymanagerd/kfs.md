## About

kactivitymanagerd is the background program behind two Plasma features: activities, which are
named workspaces you can switch between, and usage statistics. It is a session daemon: a program
that runs in the background of your login session, without a window.

It does three things:

- It owns the name `org.kde.ActivityManager` on the session bus, the D-Bus message channel that
  the programs of one login use to call each other.
- It keeps the list of activities and remembers which one is current.
- It records which files and applications are opened, in an SQLite database under
  `~/.local/share/kactivitymanagerd`. Kickoff's recent and frequent lists and KIO's
  `recentlyused:/` are built from that record.

Other programs reach the daemon through its two client libraries,
[plasma-activities](#port-plasma-activities) and
[plasma-activities-stats](#port-plasma-activities-stats).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the interface translation catalogues in `po/`.
  kpkg removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-Wno-dev` — Silences the warnings that CMake, the build system, prints for the project's own
  developers.

## Notes

The daemon is started by D-Bus activation: the session bus runs it the first time a client calls
its name. The install writes `/usr/share/dbus-1/services/org.kde.ActivityManager.service` with
an `Exec=` line naming `/usr/lib/libexec/kactivitymanagerd`, the program the session bus runs,
and a `SystemdService=` line that only a bus started by systemd reads.

The install also puts the systemd user unit that line names under `/usr/lib/systemd`. The
package lint, a set of checks on the files a build installed, refuses that directory (see
[What the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)).
`build.sh` therefore removes the directory, and the activation file is what starts the daemon.

[boost](#port-boost) is needed at build time only. The daemon uses Boost's header-only
containers. A header-only library is code that is compiled into the program that includes it,
so nothing links a Boost library.
