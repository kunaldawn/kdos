## About
Plays the short sounds of the desktop by name, from
[sound-theme-freedesktop](#port-sound-theme-freedesktop). KNotifications, KWin, Plasma and several GTK
applications use it.

## Flags
- `--enable-tdb` — The sound cache. configure stops when [tdb](#port-tdb) is missing.
- `--disable-oss` — KDOS has no OSS device.
- `--with-systemdsystemunitdir=no` — Install no systemd units.
- `--disable-lynx` — Do not make the README again.

## Notes
- Without `dont-assume-all-GdkDisplays-are-GdkX11Displays.patch`, a GTK 3 application on Wayland crashes in Xlib when
  it plays a sound. It is an upstream commit made after 0.30, the last release.
- Keep `-j1` on `make install`. libtool links each module again there, and a parallel install can do it before the
  library is in place.
- `build.sh` removes files for GDM, the GNOME session and `gnome-settings-daemon`, and `canberra-boot`, which nothing
  starts.
