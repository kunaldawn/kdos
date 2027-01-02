## About
Qt Wayland runs Qt 5 programs as Wayland clients. Without it they run under Xwayland.

## Flags
- `-no-feature-xcomposite-egl`, `-no-feature-xcomposite-glx` — leave out two X11 parts, which are built
  whenever libXcomposite is found.

## Notes

The patch brings the bundled `wayland.xml` to version 1.23.0. The [wayland](#port-wayland) port may be
newer, but when a bump of it stops this build, look first for a protocol that disagrees with the
installed headers, and update the patch.
