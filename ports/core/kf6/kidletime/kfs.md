## About

KIdleTime tells a program how long the user has been idle, meaning how long since they last
touched the keyboard or mouse. It also wakes the program when a given idle time passes or the
user comes back. It is how a session dims the screen, locks it or suspends, and how a chat
program marks itself away.

The work is done by one poller plugin per platform:

- On Wayland it asks the compositor, the program that draws the screen and delivers input,
  through the `ext-idle-notify-v1` protocol (or KDE's older `org_kde_kwin_idle`).
- Under X11 it asks through the X Sync or X Screen Saver extension.

PowerDevil and the screen locker of Plasma, [konversation](#port-konversation) and
[baloo](#port-baloo) use it.

## Flags

- `-D WITH_WAYLAND=ON` — Build the Wayland poller. It is upstream's default. With it on, the
  configure step requires [qt6-qtwayland](#port-qt6-qtwayland), [wayland](#port-wayland),
  [wayland-protocols](#port-wayland-protocols) and
  [plasma-wayland-protocols](#port-plasma-wayland-protocols).
- `-D WITH_X11=ON` — Build the X11 pollers, used by a program that runs under Xwayland, the X
  server that KWin starts for programs with no Wayland path. It is upstream's default. With it on,
  the configure step requires [libX11](#port-libX11) and [libxcb](#port-libxcb). It stops unless
  it finds the X Sync extension of [libXext](#port-libXext) or the X Screen Saver one of
  [libXScrnSaver](#port-libXScrnSaver). Both are in `depends`, the recipe's list of the ports
  this one needs, so both pollers are built. Every toolkit in the tree keeps both backends (see
  [Toolkits, Wayland and X11](../../../../docs/kdos/02-user-guide/applications.md#toolkits-wayland-and-x11)).
