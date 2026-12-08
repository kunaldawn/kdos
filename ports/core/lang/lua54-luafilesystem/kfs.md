## About

LuaFileSystem gives Lua programs access to the file system. It is the `lfs` module: `stat`,
`mkdir`, `rmdir`, directory iteration, locking and symbolic-link queries, all of which the
language's own standard library leaves out. It is one C file compiled into `lfs.so`, a module
Lua loads with `require "lfs"`.

In KDOS it exists for [Prosody](#port-prosody), the XMPP server, which is its only reverse
dependency, meaning the only port that depends on it. Prosody runs on Lua 5.4, so this port
builds against [lua54](#port-lua54), the 5.4 interpreter installed beside the newer one of the
[lua](#port-lua) port. It installs into that version's own module directory,
`/usr/lib/lua/5.4`. Prosody's startup check, `util/dependencies.lua`, treats a missing `lfs` as
fatal and refuses to start.

The port is built in `30_foundation` with the other Lua 5.4 modules Prosody depends on,
[lua54-luasocket](#port-lua54-luasocket), [lua54-luasec](#port-lua54-luasec) and
[lua54-luaexpat](#port-lua54-luaexpat).

The project has no configure step. Its `Makefile` includes a file named `config`, which sets the
Lua version, the include path, the compiler flags and the link command as `make` variables.
`build.sh` overrides each of them on the command line instead of editing that file.

## Flags

- `LUA_VERSION` — the Lua version the module is built for. `config` defaults it to an older Lua.
  It names the install directory, `$(PREFIX)/lib/lua/$(LUA_VERSION)`, and the versioned include
  directories of `config`'s default `LUA_INC`. On both the build line and the install line the
  recipe sets it to its `_lv` helper, `5.4`.
- `LUA_INC` — the compiler's include path for `lua.h`, the main Lua header. The default adds
  `$(PREFIX)/include`, which is `/usr/local/include`, as well as the versioned directories. The
  recipe sets only `/usr/include/lua5.4`, where the [lua54](#port-lua54) port installs its
  headers. `config` reads `LUA_INC` only inside its own `CFLAGS`, which the next switch replaces.
  The include directory that reaches the compiler is therefore the one written into that
  replacement.
- `CFLAGS` — the compiler flags. This replaces `config`'s whole `CFLAGS`, which is its warnings,
  `-O2 -fPIC` and the include path. The replacement is the tree's exported flags with `-fPIC` and
  the include directory appended. The tree's flags already carry `-fPIC`. The include directory
  has to be named here, because the override drops `config`'s.
- `LIB_OPTION` — the link command's options. `config` sets `-shared` and nothing else, so the
  module would be linked without the tree's `LDFLAGS` (`-z now`, `--as-needed`, the build ID).
  The replacement keeps `-shared` and adds them.
- `PREFIX=/usr` — the install root. `config` defaults to `/usr/local`, which the package lint
  refuses.

## Notes

The include directory in `CFLAGS` and `LUA_VERSION` on the install line have to name the same
Lua version. The first chooses the headers and the second chooses the directory. With two
different values, the module is compiled for one interpreter and put where only the other looks
for it. The recipe takes both from `_lv`, so they cannot differ.

Lua 5.4 looks for C modules in `/usr/lib/lua/5.4` because the [lua54](#port-lua54) port's
`lua-root-usr.patch` changes `LUA_ROOT` in `luaconf.h` from `/usr/local/` to `/usr/`. Without
that patch, a module installed here would not be found.
