## About

PowerDevil is Plasma's power manager: the part of the desktop that saves power and reacts to the
lid, the power key and the battery. Its daemon (a program that runs in the background),
`org_kde_powerdevil`, does this work:

- It dims and blanks the screen when the session is idle.
- It suspends or powers off on the idle, lid, power-key and low-battery events its profiles name.
- It sets screen and keyboard brightness.
- It switches the power profile.

The package also installs the battery and brightness applet, the Power Management settings module
and a KRunner plugin for the same controls.

The suspend and the power-off themselves go through `org.freedesktop.login1`, a service on D-Bus,
the message bus that programs use to talk to each other. [elogind](#port-elogind) serves it in
KDOS. The inhibitors that keep the lid and the power key away from the system's own handling
while a session runs go through it too.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the interface translation catalogues in `po/`.
  kpkg removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_DDCUtil=ON` — Makes the configure step stop if libddcutil, from
  [ddcutil](#port-ddcutil), is not found. The library sets an external monitor's brightness over
  DDC/CI, the protocol a computer uses to send commands to a monitor. Upstream builds this in when
  the library is found and says nothing when it is not. Without it the brightness slider moves
  only a laptop's own panel.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes the configure step stop if
  [kdoctools](#port-kdoctools) is not found. The handbook is built with it, and upstream treats
  it as optional.
- `-Wno-dev` — Silences the CMake warnings that are meant for the project's own developers.

## Notes

The power button shuts down in a KDOS session. `/usr/share/kdos/xdg/powerdevilrc` sets
`PowerButtonAction=8` in the `AC`, `Battery` and `LowBattery` profiles, so the button does what
elogind's `HandlePowerKey=poweroff` does at the login screen. Upstream's default is the logout
screen, which waits for a choice with no countdown and which Plasma does not show over a locked
screen. KWin hands the key to PowerDevil at the lock screen too, so the shut down works there. A
press held for a second is `PowerDownAction`, left at the logout screen. The settings live in that
file and not in a patch because a user's choice on the Power Management page outranks them.

`plasma_session` starts the daemon from the XDG autostart entry
`/etc/xdg/autostart/powerdevil.desktop`, phase 0. An autostart entry is a file that names a
program for the desktop session to start at login. `plasma_session` runs the entries in three
phases, and phase 0 is the first.

The install also puts a systemd user unit under `/usr/lib/systemd`. The package lint refuses that
directory (see
[What the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)),
so `build.sh` removes it. The entry carries `X-systemd-skip=true`, which only a systemd session
reads.

The power profile switch appears in the battery applet and in the settings. It calls
`org.freedesktop.UPower.PowerProfiles` on the system bus and nothing else.
[tlp-pd](#port-tlp-pd) serves that name over TLP's own profiles. With no provider, the applet
shows no switch and tells the user to install `power-profiles-daemon`, which is not a port.
Battery levels and the AC state come from [upower](#port-upower) through Solid. Both are in
`depends` because they are needed at run time, with [elogind](#port-elogind).

Brightness on a laptop panel is written by `backlighthelper`. It is a KAuth helper: a small
program that runs as root under [polkit](#port-polkit) to do one privileged task for the desktop.
The polkit policy that PowerDevil ships upstream lets the user at the active session use this
helper without a password. Three more helpers follow the same path: `chargethresholdhelper` for
the battery's charge limits, `discretegpuhelper` and `wakeupsourcehelper`. polkit is in `depends`
for run time, because without its daemon every helper call fails.

The Power settings show the battery's charge limits only when the helper's `getthreshold` action
answers, and hide them when it fails. [tlp](#port-tlp) writes the same sysfs files from
`tlp.conf` each time it applies a profile, so a limit the helper wrote would last only until TLP
next ran. For that reason KDOS's polkit rules (`/etc/polkit-1/rules.d/50-kdos.rules`) refuse the
two writes, `org.kde.powerdevil.chargethresholdhelper.setthreshold` and `.setconservationmode`,
for everyone. They leave the two reads at upstream's defaults. The result is that the page shows
the limits TLP set and cannot change them.

libddcutil opens the `/dev/i2c-*` node of each monitor's DDC channel. An external monitor's
brightness therefore follows the slider only where the user can open that node. KDOS's udev rule
`/etc/udev/rules.d/70-kdos-i2c.rules` gives the `video` group read and write access to the nodes
whose adapter belongs to a display controller, and to no other I²C bus. The desktop user is in
`video`.
