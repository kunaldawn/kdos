## About

[system-config-printer]{.idx} adds printers to [CUPS](#port-cups) and changes their settings. The menu
calls it Print Settings. [print-manager](#port-print-manager) asks its D-Bus service for drivers.

## Flags

- `--without-udev-rules` — no queue is made when a USB printer is plugged in; it is upstream's default.
- `--with-xmlto` — builds the manual pages.

## Patches

- `makefile-am-fix-setup-py-install.patch` — passes `DESTDIR` to `setup.py` as `--root`, so the installed paths do not name the staging directory.

## Notes

- Both patches change autotools input, so `autoreconf` must run after them.
- `build.sh` deletes the autostart entry of the print applet. The applet draws only in an X11 tray, and
  would run in every session with no icon.
- It also writes its own desktop entry, whose `StartupWMClass` is the window's app id.
