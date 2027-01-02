## About

Weston is a small Wayland compositor. KDOS uses it for tests: `testing/atspi/headless.sh` runs it without
a display, because KWin needs a graphics device.

## Flags

- `-Dbackend-headless=true`, `-Dbackend-wayland=true` — no display, or a window in Plasma.
- `-Dbackend-drm=false` — it needs `libseat`, which is not a port.
- `-Dbackend-default=headless` — the usual default, `drm`, is not built.
- `-Drenderer-gl=false` — draws on the processor.

## Notes

`build.sh` deletes the session file, or the login screen would offer a Weston that stays black.
