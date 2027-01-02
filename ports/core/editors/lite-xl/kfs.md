## About
A small text editor written mostly in Lua, drawn through SDL3.

## Flags
- `--wrap-mode=nofallback` — Stop when Lua, PCRE2 or FreeType is missing, not build the static copy of
  it that the source carries.
- `-Duse_system_lua=true` — Use [lua54](#port-lua54). When off, Lua is always built from the copy.
- `-Ddirmonitor_backend=inotify` — The default picks a backend by probing.

## Notes
- `cve-2025-12121-remove-legacy-exec-function.patch` has its `core.lua` hunk cut against this release,
  not upstream's tree. It must replace the `system.exec` call after the already-open check, or opening
  another folder raises a Lua error.
- `build.sh` writes the menu entry. `StartupWMClass` must be `com.lite_xl.LiteXL`, the app_id that
  `main.c` sets. Do not add `inode/directory`: Lite XL would become the folder opener.
