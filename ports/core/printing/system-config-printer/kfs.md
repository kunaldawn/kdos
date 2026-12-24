## About

[system-config-printer]{.idx} is the GTK 3 printer-configuration program for [CUPS](#port-cups),
the printing system, written in Python. With it you can find printers, add and remove print
queues, pick a driver or PPD for each, and change a queue's options. A print queue is what CUPS
calls a printer you can send jobs to, and a PPD is a file that tells CUPS what one printer model
can do.

It also installs the `cupshelpers` Python module it is built on. The desktop entry calls it Print
Settings.

## Flags

- `--without-udev-rules` — Do not install the USB auto-configuration helper. The helper is a set
  of udev rules, which the system runs when hardware appears, that add a print queue when a USB
  printer is plugged in. Leaving it out is upstream's default. Queues are set up through
  cups-browsed and this program.
- `--without-systemdsystemunitdir` — Install no systemd unit, the file that would start a service
  under systemd. Without the switch configure asks pkg-config for systemd's unit directory; KDOS
  has no systemd (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).
- `--with-xmlto` — Build the manual pages from DocBook, an XML format for documentation, with
  `xmlto`, through [docbook-xml](#port-docbook-xml) and [docbook-xsl](#port-docbook-xsl).

## Patches

- `makefile-am-fix-setup-py-install.patch` — makes the Python module's install rule in `Makefile.am` call `setup.py install --root=$(DESTDIR) --prefix=$(prefix)` instead of `--prefix=$(DESTDIR)$(prefix)`, so the module is staged under `DESTDIR` while its installed paths name `/usr`, not the staging directory.

## Notes

**The build files are regenerated.** `build.sh` applies both patches and then runs
`autoreconf -fi`, which rebuilds the configure script and makefiles from `configure.ac` and
`Makefile.am`, the two files the patches change.

The first patch, `gettext-1.0.patch`, is upstream's own fix to `configure.ac`:

- it drops the `AX_REQUIRE_DEFINED([AM_GNU_GETTEXT])` check, which fails under gettext 1.0's
  macros because they do not allow `AM_GNU_GETTEXT` to be used without arguments;
- it adds `AC_CONFIG_MACRO_DIR([m4])` so the gettext macros are found.

**The print applet is not started.** `build.sh` removes
`/etc/xdg/autostart/print-applet.desktop`, the file that would start the applet at every login.
The print applet is a `GtkStatusIcon`, which draws only on an X11 tray. Started in every session,
it would run with no icon to show.

**The desktop entry is replaced.** `build.sh` replaces upstream's desktop entry, the file that
puts the program in the application menu. The program calls
`GLib.set_prgname("system-config-printer")`, which becomes its Wayland app id, the name its
windows report to the desktop, and the entry names it in `StartupWMClass`. `Icon=printer` is the
printer icon of the KDOS icon theme.
