## About

libepoxy finds OpenGL functions when a program first calls them, through EGL or GLX. GTK, Xwayland,
QEMU and Blender use it.

## Notes

- It opens [libglvnd](#port-libglvnd)'s libraries with `dlopen`, so `readelf` does not show them.
- `-Degl=yes` serves Wayland programs and `-Dglx=yes` X11 ones. Both are named, because the default only
  probes for them.
