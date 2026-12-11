## About
[sc-im]{.idx} is a spreadsheet for the terminal with vi-style keys, descended from `sc`. Because a
spreadsheet is a grid of cells, it runs at the console font with nothing lost.

It works with these formats and tools:

- it reads and writes its own `.sc` files and CSV;
- it reads `.xlsx` and `.ods` through [libxml2](#port-libxml2) and [libzip](#port-libzip);
- it writes `.xlsx` through [libxlsxwriter](#port-libxlsxwriter);
- it runs Lua scripts;
- it plots through [gnuplot](#port-gnuplot).

## Flags
- `-Wno-error` — Exported in `CFLAGS`, the compiler flags. It turns any `-Werror`, which makes a
  warning stop the build, back into plain warnings. This release's makefile adds no `-Werror` of
  its own.
- `LUA_PKGNAME=lua` — The `pkg-config` name of the Lua that scripting links. Left unset, the
  makefile takes the highest-versioned `luaX.Y` name `pkg-config` lists, so the result would follow
  which of [lua](#port-lua) and [lua54](#port-lua54) happened to be installed. `lua` is the lua
  port's own `.pc` file, which lua54 does not install.
- `CPPFLAGS=-g0` — Leave debug information out of every object file. The makefile adds `-g` to
  `CFLAGS`, and make's built-in compile rule puts `CPPFLAGS` after `CFLAGS`, so `-g0` comes later
  on the command line and cancels it.
- `THEMEDIR=/usr/share/sc-im/themes` — Install the colour themes beside sc-im's other data.
  Upstream's default is `$(prefix)/share/themes`, the directory that holds desktop toolkit
  themes.

## Notes
`build.sh` exports `CFLAGS` and does not pass them on the `make` command line. The makefile
builds its whole configuration with `CFLAGS +=`: the help path, the configuration directory, the
history file, the ncurses and colour switches and every other `-D` the source reads. An assignment
on the command line would replace all of it, and the build then fails on
`'CONFIG_DIR' undeclared`. When `CFLAGS` is exported, the tree's flags are the base and the
makefile appends to them.

For the same reason the clipboard commands cannot be set from outside, which is what
`wayland-clipboard.patch` is for. With it, `:ccopy` and `:cpaste` go through `wl-copy` and
`wl-paste` from [wl-clipboard](#port-wl-clipboard) instead of `xclip`.

The `.xlsx` and `.ods` readers, the `.xlsx` writer, Lua and plotting have no flag. Each is a
probe, a test the makefile runs to see what is installed. It asks `pkg-config` for `libxml-2.0`
and `libzip`, for `xlsxwriter` and for the Lua package, and it defines `GNUPLOT` only when
`which gnuplot` answers at build time. A failed probe leaves the feature out of a build that
otherwise succeeds, which is why each of those is in `depends`. Legacy `.xls` import needs
libxls, which is not a port, so that probe finds nothing.

The desktop entry is KDOS's own, with `Terminal=true`, which starts the program in a terminal
window.
