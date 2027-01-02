## About
Lua is a small scripting language that programs embed. [wireplumber](#port-wireplumber) runs its sound
rules in it; wireshark, weechat and gnuplot use it too. Software that needs the older series uses
[lua54](#port-lua54).

## Flags
- `MYCFLAGS="$CFLAGS -DLUA_COMPAT_5_2 -DLUA_COMPAT_5_1 -fPIC"` — The makefile sets its own `CFLAGS`, so the
  tree's go here. This release reads neither `LUA_COMPAT` name.
- `linux-readline` — Gives the prompt line editing.
- `-Wl,-whole-archive` — Puts all of `liblua.a` into the shared library, which upstream does not build.
- `INSTALL_DATA="cp -d"` — Copies the library's links as links.

## Patches
- `lua-root-usr.patch` — Looks for modules under `/usr`, and not `/usr/local`.

## Notes
- **`lua.pc` is written in two parts.** Only the first is unquoted, to fill in the version. In one quoted
  part the version would be the text `$version`, and programs such as tio would find no Lua.
- **Keep the link `lua$_majorver.pc`.** wireplumber asks for Lua by version and would otherwise get 5.4.
- **The headers are in `/usr/include`.** A program with its own Lua must put its directory first; see
  [A bundled header shadowed by the system's](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-bundled-header-shadowed-by-the-systems).
