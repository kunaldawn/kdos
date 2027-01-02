## About

Pillow is the Python imaging library, imported as `PIL`.

## Flags

- `-C tiff=enable` — with the other `enable` switches, stop when the library is missing; upstream leaves
  the format out.
- `-C xcb=disable` — no screen capture from X11, which shows nothing of a Wayland desktop.

## Notes

`AR`, `NM` and `RANLIB` must be GCC's own while `-flto` is on. With the plain `ar` the build succeeds,
and `import PIL.Image` then fails on `getRawModeData`.
