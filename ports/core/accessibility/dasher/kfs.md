## About

Dasher writes text without a keyboard: you steer a pointer, an eye tracker or a switch into boxes of
letters. It runs under Xwayland, and its direct mode types only into other X11 windows.

## Flags

- `--enable-atspi` — direct mode types through AT-SPI, and configure stops if it is missing.
- `--enable-speech=speechdispatcher` — left unset, a missing speech library is only a warning.
- `--with-gsettings` — without it, preferences fall back to GConf or are not stored.
- `--without-gnome` — the GNOME help needs yelp-tools, which is not a port.

## Patches

- `atspi-no-extern-c.patch` — drops the `extern "C"` around `<atspi/atspi.h>`; GLib's headers use C++ templates, which do not compile inside it.
- `x11-backend.patch` — Debian's: forces GDK's X11 backend, because Dasher reads the pointer with X11 calls.

## Notes

The source is a git snapshot. `build.sh` writes `.tarball-version`, or configure would ask
`git describe` for the version and find no repository.
