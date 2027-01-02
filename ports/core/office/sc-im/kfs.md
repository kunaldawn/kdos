## About
A spreadsheet for the terminal with vi-style keys. It reads `.xlsx` and `.ods`, writes `.xlsx`, and
plots through [gnuplot](#port-gnuplot).

## Flags
- `LUA_PKGNAME=lua` — Unset, the makefile takes the highest Lua that is installed.
- `CPPFLAGS=-g0` — Cancels the makefile's `-g`, which comes before it.
- `THEMEDIR=/usr/share/sc-im/themes` — The default is the directory of the desktop's themes.

## Notes
- Export `CFLAGS`; never put it on the `make` command line. The makefile adds its configuration to it,
  and would lose it all: the build stops on `'CONFIG_DIR' undeclared`.
- The makefile probes for libxml2, libzip, libxlsxwriter, Lua and `gnuplot`, and drops a feature
  without an error. Only `depends` keeps them.
