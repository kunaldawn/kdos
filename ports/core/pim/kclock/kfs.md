## About

KClock is KDE's clock application. It offers alarms, timers, a stopwatch and a list of world
clocks. It is a Kirigami program from the convergent set; Kirigami is KDE's toolkit for
applications that work at any screen size.

Alarms and timers belong to `kclockd`, a small daemon (a program that runs in the background). It
is started from the session's autostart directory and by D-Bus activation, where the session's
message bus starts a program when something first calls it. An alarm therefore rings with the
window closed.

The port also installs a panel widget showing the next alarm and a KRunner plugin for setting
timers.

## Flags

- `-D BUILD_PLASMOID=ON` — Builds the panel widget, which links [libplasma](#port-libplasma). This
  is upstream's default. It is stated so that a missing libplasma stops the configure step
  instead of being a reason to turn the widget off.
- `-D KCLOCK_BUILD_SHELL_OVERLAY=ON` — Builds the popup that appears over the lock screen for a
  ringing alarm or a finished timer. It uses the `kde_lockscreen_overlay_v1` protocol from
  [plasma-wayland-protocols](#port-plasma-wayland-protocols). This is upstream's default, stated
  for the same reason. The desktop entry names the interface in `X-KDE-Wayland-Interfaces`, which
  is how KWin grants it.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The English-only
  rule that applies to every package would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The autostart entry for `kclockd` names the icon `kclock`, and the package installs it only as
`org.kde.kclock`. `build.sh` therefore links the one name to the other.

`kclockd` wakes the machine for an alarm through PowerDevil's `org.kde.Solid.PowerManagement`
interface. The Plasma session provides it, so it is not in `depends`, the recipe's list of the
ports this one needs. Without PowerDevil the daemon counts down with an ordinary timer, which
rings only while the machine is awake.

The default alarm sound is from [ocean-sound-theme](#port-ocean-sound-theme), with the
freedesktop theme as the fallback, so the theme is in `depends` for run time. The plasmoid, which
is Plasma's name for a widget, has a configuration page that imports `org.kde.kcmutils` from
[kcmutils](#port-kcmutils). The clock face draws with [ksvg](#port-ksvg).

The daemon's D-Bus activation file names `kclockd` by path and carries no `SystemdService=`
line, so the session bus starts it directly.

The lock-screen overlay links Qt's private `GuiPrivate` and `WaylandClientPrivate` modules from
[qt6-qtbase](#port-qt6-qtbase) and [qt6-qtwayland](#port-qt6-qtwayland). Qt does not keep its
private API stable between releases, so the port is rebuilt with every Qt release, as every port
that uses a private Qt header is.
