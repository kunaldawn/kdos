## About

KDED is `kded6`, the session daemon that hosts KDE's background modules. A daemon is a program
that runs in the background with no window. Its modules are plugins in the `kf6/kded` namespace
that a desktop or a library installs. `kded6` loads a module at login, or the first time
something on the session bus (the D-Bus message bus of one login session) asks for it.

[kio](#port-kio)'s trash and `remote:/` notifiers run in it, as do the Plasma modules for the
status notifier watcher, the display configuration and the keyboard layout. The daemon is D-Bus
activatable as `org.kde.kded6`, which means the bus can start it when a program calls that name,
and [plasma-workspace](#port-plasma-workspace) starts it with the session.

## Notes

The install puts a systemd user unit, `plasma-kded6.service`, under `/usr/lib/systemd`. `build.sh`
removes the directory, because KDOS ships no systemd unit (see
[No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager)).
Activation works without the unit: the D-Bus service file that the install puts beside it starts
`/usr/bin/kded6` directly.

[kdoctools](#port-kdoctools) is optional upstream and is in `depends`; it builds the manual page
of `kded6`.

`KF_SKIP_PO_PROCESSING`, the switch that other KDE Frameworks ports pass to skip their
translations, is not passed here. The port's only translations are those of that manual page.
`kdoctools_install()` builds them whatever the switch says, and kpkg's language rule removes them
from the package (see
[Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
