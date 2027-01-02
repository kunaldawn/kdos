## About

wev opens a window and prints every input event that the desktop sends it: keys, pointer, touch and
tablet. It is for Wayland what `xev` is for X11.

## Patches

- `release-flags.patch` — passes the tree's `LDFLAGS` to the link and drops the fixed `-g`.
