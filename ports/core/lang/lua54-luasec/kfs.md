## About

LuaSec adds TLS, the encryption used by HTTPS and other secure connections, to
[LuaSocket](#port-lua54-luasocket). It is built on [openssl](#port-openssl): it wraps a socket in
an encrypted connection and adds the `ssl.https` module.

This port builds it for [lua54](#port-lua54) alone, for [prosody](#port-prosody), whose TLS it
provides. Prosody starts without LuaSec and reports it as a missing dependency. By default,
though, Prosody requires an encrypted stream before a client may authenticate (its
`c2s_require_encryption` option), so without LuaSec no client can log in.

LuaSec has no configure step, and its makefile defaults to Lua 5.1's module directories. The
recipe therefore passes every path on the `make` command line, where it beats the makefile's own
`?=` defaults. A `?=` assignment sets a variable only when nothing else has set it.

## Flags

- `linux` — The make target. It builds with upstream's Linux compile and link flags. The bare
  `make` builds nothing and prints the list of platforms.
- `LUA_VERSION=$_lv` — Changes nothing in the build: none of LuaSec's makefiles read it. What
  ties the build to 5.4 is the include path and the two install directories.
- `INC_PATH="-I/usr/include/lua$_lv"` — The header directory, written with its `-I`, in place of
  upstream's `-I/usr/include`. The lua port's headers are in `/usr/include`, so the default would
  compile a 5.4 module against the newer series' `lua.h`.
- `LUAPATH=/usr/share/lua/$_lv` — Where the parts written in Lua, `ssl.lua` and `ssl/https.lua`,
  go, in place of upstream's `/usr/share/lua/5.1`. It is passed to the install step as well.
- `LUACPATH=/usr/lib/lua/$_lv` — Where the compiled module, `ssl.so`, goes, in place of
  `/usr/lib/lua/5.1`.

## Notes

LuaSec compiles its own private copy of a few LuaSocket C files into `ssl.so` and links that, not
the installed LuaSocket. The dependency on [lua54-luasocket](#port-lua54-luasocket) is for run
time: `ssl.https` and Prosody load the `socket` module that LuaSec wraps.

The recipe does not pass the tree's `CFLAGS` and `LDFLAGS` on the command line. They reach the
build from the environment, because LuaSec's makefile adds its own flags to them with `+=`
rather than assigning them.
