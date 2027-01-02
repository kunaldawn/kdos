## About
[wxWidgets]{.idx} is a C++ toolkit that draws with the platform's own widgets, here [GTK 3](#port-gtk3). KiCad,
PrusaSlicer, Audacity, FileZilla and other applications use it.

## Flags
- `-DwxUSE_SYS_LIBS=ON` — With the six `sys` switches, uses the ports, not the copies in the source.
- `-DwxUSE_GLCANVAS_EGL=ON` — Draws OpenGL on Wayland and X11; the other choice works only on X11.
- `-DwxUSE_LIBSDL=ON` — Plays sound through [sdl2-compat](#port-sdl2-compat). Otherwise wx uses `/dev/dsp`, which
  KDOS does not have.
- `-DwxUSE_APPINDICATOR=ON` — The only tray icon that works on Wayland.
- `-DwxUSE_LIBGNOMEVFS=OFF` — GNOME VFS is not a port.
- `-DwxUSE_DETECT_SM=OFF` — No search for an X11 session manager.

## Patches
- `largefile.patch` — Always defines `HAVE_LARGEFILE_SUPPORT`, as the default option already does.
- `musl-locale-l.patch` — musl lacks five number functions that take a locale, such as `strtol_l`. This uses the
  plain ones.
- `no-langinfo-h.patch` — Builds without `langinfo.h`. `wxLocale::GetInfo` then returns no date and time formats.

## Notes
- **`ON` does not make a library required.** wx drops the feature, sometimes without a message. The checks
  at the end of `build.sh` catch most of them, but not the tray icon; look for
  `wxUSE_APPINDICATOR` in configure's output.
- **Build in `_build`.** The source has a `build/` directory of its own.
