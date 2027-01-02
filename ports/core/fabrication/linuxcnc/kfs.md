## About

LinuxCNC runs machine tools from G-code. KDOS ships it as the simulator: it has no setuid file, so
it cannot drive a machine.

## Flags

- `-lintl` — configure finds `gettext()` in musl, but the header renames it to libintl's.
  `--no-as-needed` keeps the library.
- `PYTHON_BIN` — configure does not find this Python by itself.
- `--disable-check-runtime-deps` — The check stops without Tclx, which is not a port.
- `--disable-gtk2` — GTK 2 is not a port.
- `EXTRA_DEBUG=-g0` — With `ULFLAGS` and `XHC_WHB04B6_DEBUG`, take out the `-g` that `CFLAGS` does
  not reach.

## Patches

- `musl.patch` — Replaces or guards the glibc-only calls, and includes the headers that musl needs by name.
- `tcl9.patch` — Upstream's port to Tcl/Tk 9, from its master branch.
- `no-preconv.patch` — Writes the HAL manual pages without groff's `preconv`; mandoc reads UTF-8.
- `link-ldflags.patch` — Adds `$(LDFLAGS)` to two link rules that leave it out.
- `pygi-glib.patch` — Imports GLib through PyGObject; PyGTK is not a port.

## Notes

- **setuid bits** are cleared for `rtapi_app` and `linuxcnc_module_helper`.
- **`/etc/X11` and `/lib/linuxcnc`** are removed; kpkg refuses the first.
- **Python modules** go to Debian's `dist-packages`, where this Python does not look. `build.sh`
  moves them.
- **Desktop entries.** The wizards' entries must be `stepconf.desktop` and `pncconf.desktop`, the
  names of their windows. Upstream's latency histogram needs BLT, which is not a port.
