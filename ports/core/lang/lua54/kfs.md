## About
Lua 5.4 is the older series, for programs that do not run on the system's [lua](#port-lua):
[prosody](#port-prosody), vlc, darktable and libinput among them. Every file carries the version, so
[both can be installed](../../../../docs/kdos/05-developer/writing-ports.md#a-second-version-beside-the-first).

## Flags
- `MYCFLAGS="$CFLAGS -DLUA_COMPAT_5_3 -fPIC"` — The makefile sets its own `CFLAGS`, so the tree's go here.
- `linux-readline` — Gives the prompt line editing.
- `-Wl,-whole-archive` — Puts all of `liblua.a` into the shared library, which upstream does not build.

## Patches
- `lua-root-usr.patch` — Looks for modules under `/usr`, and not `/usr/local`.

## Notes
- **Never run `make install`.** It writes the [lua](#port-lua) port's file names. `build.sh` installs each
  file under its versioned name.
- **`lua5.4.pc` is written in two parts**, for the reason in the [lua](#port-lua) note.
- **A program must use its `Cflags`.** The headers in plain `/usr/include` are the newer Lua's.
