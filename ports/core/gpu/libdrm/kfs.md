## About

libdrm is how programs talk to the kernel's graphics drivers. Mesa, KWin, VA-API and Xwayland sit on
it. It is built for PC graphics cards and none of the ARM ones.

## Flags

- `-D man-pages=enabled` — stops if `rst2man` is missing, where the default builds no pages.
- `-D valgrind=disabled`, `-D cairo-tests=disabled` — on `auto` the result would depend on what was built first.
- `-D intel=enabled`, `-D amdgpu=enabled`, `-D radeon=enabled`, `-D nouveau=enabled`, `-D vmwgfx=enabled` — the drivers Mesa links; each must build, or configure stops.
- `-D install-test-programs=true` — installs `modetest` and the others, which upstream builds and leaves behind.
