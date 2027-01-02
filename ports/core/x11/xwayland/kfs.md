## About

Xwayland is the one X server in KDOS. [KWin](#port-kwin) starts it for programs that have no Wayland
path.

## Flags

- `-Dglx=true`, `-Ddri3=true` — OpenGL for X11 programs, with [mesa](#port-mesa)'s GLX; without
  either, they fail or draw slowly.
- `-Dxvfb=false` — Xwayland is the only X server KDOS ships.
- `-Dxwayland_ei=false`, `-Dlibdecor=false`, `-Dsha1=libcrypto` — `auto` would depend on what was
  built first.
- `-Dxkb_output_dir=/var/lib/xkb` — Compiled keymaps stay out of `/usr`.
- `-Ddefault_font_path` — The two font directories KDOS fills. Programs in a box use them too: the
  server cannot see a box's fonts.

## Notes

- Without Mesa's `gbm`, configure silently drops GPU buffer sharing.
- KWin's support for Xwayland is optional when it is configured. The dependency of KWin on this port
  keeps it built in.
