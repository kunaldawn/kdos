## About
[FLTK]{.idx}, the Fast Light Toolkit, draws the windows of fldigi, flrig and Gmsh, among others. A
program uses Wayland where it can and X11 otherwise. `FLTK_BACKEND=x11` forces X11. FLUID, its
interface designer, and `fltk-options` come with it.

## Flags
- `CFLAGS=`, `CXXFLAGS=` — Empty for `cmake`, which would write the tree's flags into `fltk-config`, and so into every program built with it. They go in through `-DCMAKE_C_FLAGS_RELEASE`.
- `-DFLTK_BUILD_SHARED_LIBS=ON` — The default is static libraries only.
- `-DFLTK_OPTION_CAIRO_WINDOW=ON`, `-DFLTK_OPTION_CAIRO_EXT=ON` — Let a program draw in its windows with Cairo.

## Notes
FLTK builds its own copy of [libdecor](#port-libdecor), without stopping, when the port is older than
0.2.0 or has no `/usr/lib/libdecor/plugins-1`. Check this after a change to that port.

`build.sh` writes the two desktop entries itself. An FLTK window's Wayland name is the program's file
name, and `StartupWMClass` must be the same for the desktop to match the two.
