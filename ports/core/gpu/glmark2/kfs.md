## About

glmark2 measures OpenGL and OpenGL ES in one score. The programs draw in a Wayland window, on the bare
display from a text console (`-drm`) or offscreen (`-gbm`). See
[Which tool answers which question](../../../../docs/kdos/05-developer/testing.md#which-tool-answers-which-question).

## Flags

- `-Dflavors=wayland-gl,wayland-glesv2,drm-gl,drm-glesv2,gbm-gl,gbm-glesv2` — configure stops on the empty default; the X11 flavours are left out.

## Patches

- `wayland-generated-header.patch` — makes every program wait for the generated `xdg-shell-client-protocol.h`, which a parallel build could otherwise miss.
