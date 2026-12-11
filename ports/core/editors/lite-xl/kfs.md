## About

Lite XL is a small text editor written mostly in Lua, a scripting language. Its C core draws
through SDL3 and FreeType and needs no toolkit. Its editing commands, syntax highlighting and
plugins are all Lua files under `/usr/share/lite-xl`.

## Flags

- `--wrap-mode=nofallback` — Uses the system's Lua, PCRE2 and FreeType and never a meson wrap. A
  wrap is meson's way of building a dependency from a copy of its source. The source carries wraps
  for all three, each of which builds a static copy. With this mode a missing system library is a
  configure error instead (see
  [meson](../../../../docs/kdos/05-developer/writing-ports.md#meson)).
- `-Duse_system_lua=true` — Looks for Lua by pkg-config name, among them `lua5.4` from the
  [lua54](#port-lua54) port. The option is off by default upstream. When it is off, Lua is always
  built from its wrap, which `nofallback` refuses.
- `-Ddirmonitor_backend=inotify` — Watches the project directory with inotify, the Linux kernel's
  way of telling a program when files change. Upstream's default, an empty value, probes for a
  backend. Naming it keeps the choice the same on every build.

## Notes

Both patches are git commits with their own descriptions.

`cve-2025-12121-remove-legacy-exec-function.patch` removes `system.exec`, which handed a string to
`system()`, the C function that runs a string through the shell. Three callers change to start an
argument vector through `process.start` instead: `core:open-project-folder`
(`data/core/commands/core.lua`), the folder drop in `rootview.lua` and the tree view's
*Open in System*. The patch's `core.lua` hunk is cut against 2.1.8 rather than upstream's tree. It
must replace the `system.exec` call after the already-open check, or any other folder raises a Lua
error on a function the patched C side does not register.

`poor-text-rendering-20260312-a17c0455.patch` stops lite-xl setting its own LCD filter weights
under slight and full hinting, which leaves FreeType's filter in place. Upstream's issue reports
poor text rendering with those weights.

Upstream's icon is SVG only, which `build.sh` rasterises to PNG for the panel.

Upstream's menu entry is replaced. SDL3 takes the Wayland app_id, the name a window reports so
that the desktop can match it to its menu entry, from the metadata `main.c` sets,
`com.lite_xl.LiteXL`, and not from the program's name. The entry claims no MIME types:
`inode/directory` would make Lite XL the folder opener, and `mimeapps.list` is where the default
text editor is chosen.
