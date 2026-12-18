## About

xsettingsd is a daemon, a program that runs in the background. It serves XSETTINGS, the X11
protocol through which a GTK program learns the theme, icon theme, fonts, font rendering and
cursor. GTK is a toolkit, a library that draws a program's buttons, menus and windows. X11 is the
older Linux display system, and on KDOS a program written for it runs under Xwayland.

A GTK program running under Xwayland cannot read those settings from the Wayland session, so
without xsettingsd every X11 GTK window draws GTK's defaults. Plasma's
[kde-gtk-config](#port-kde-gtk-config) starts it inside the session and writes
`~/.config/xsettingsd/xsettingsd.conf` from the settings it applies. Nothing else on KDOS runs it.

## Notes

The install puts a systemd user unit, `xsettingsd.service`, under `/usr/lib/systemd/user`, with
no switch to skip it. A unit is a file that tells systemd how to start a service, and KDOS has no
systemd (see
[No systemd init, units or service manager](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager)).
`build.sh` removes the directory, and then `/usr/lib`, which nothing else in the package uses, so
the package does not carry an empty directory.

The tests need googletest, a C++ testing library, and are built only with `BUILD_TESTING` on.
The configure step looks for googletest either way, so `-D BUILD_TESTING=OFF` keeps the tests
from being built against whatever googletest the build root holds.

`dump_xsettings`, which prints what the running X server's settings owner serves, is installed
beside the daemon.
