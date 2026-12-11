## About
[FLTK]{.idx}, the Fast Light Toolkit, is a small C++ GUI library: the code a program uses to
draw its windows, buttons and menus. Two tools come with it. FLUID is its interface designer:
you lay out a window in it, and it writes the C++ code for that window. `fltk-options` sets
FLTK's system and user options.

In KDOS it draws fldigi, flrig and Gmsh, among others. It is built as one hybrid library, which
means one library that can talk to either kind of display. A program uses Wayland when a Wayland
display is reachable and X11 otherwise. Setting `FLTK_BACKEND=x11` in the environment sends it
to Xwayland, the X server that runs inside the Wayland session.

## Flags
- `CFLAGS=` — with `CXXFLAGS=` in front of `cmake`: start CMake with both compiler-flag
  variables empty. The tree's flags are handed over in `-DCMAKE_C_FLAGS_RELEASE` and
  `-DCMAKE_CXX_FLAGS_RELEASE` instead. FLTK compiles with both sets, so the library is still
  built with the tree's flags and `-O3`. What changes is `fltk-config`, the script that tells
  other builds how to compile against FLTK. It records `CMAKE_C_FLAGS`, which CMake fills from
  the environment's `CFLAGS`, as the `--cflags` and the `--cxxflags` it hands to every program
  built against FLTK, and it leaves the Release flags out. With the environment empty, those
  outputs carry FLTK's own include and feature flags and none of this build's. A C-only flag
  such as `-std=gnu11` therefore does not reach a C++ consumer's compile line.
- `-DFLTK_BACKEND_WAYLAND=ON` — with `-DFLTK_BACKEND_X11=ON`: build both display backends into
  one library, which is the hybrid library. The Wayland backend draws with [cairo](#port-cairo)
  and lays out text with [pango](#port-pango). A hybrid build draws its X11 windows the same
  way, so the X11 half needs pango's `pangoxft` as well.
- `-DFLTK_USE_SYSTEM_LIBDECOR=ON` — use the [libdecor](#port-libdecor) port instead of compiling
  the copy FLTK carries. libdecor draws the frame around a window, and on Wayland the frames
  come from the plugins that port installs. configure falls back to the bundled copy without
  failing when the port is older than 0.2.0 or its `libdecor/plugins-1` directory is missing.
- `-DFLTK_USE_DBUS=ON` — use D-Bus, the message bus that desktop programs talk to each other
  over. FLTK's Wayland backend needs it to read the desktop's cursor theme.
- `-DFLTK_BUILD_SHARED_LIBS=ON` — build the shared libraries as well as the static archives
  FLTK always builds. A program links the shared ones by default. Off by upstream's default.
- `-DFLTK_BUILD_GL=ON` — build `libfltk_gl`, FLTK's OpenGL library. It uses OpenGL on EGL under
  Wayland and on GLX under X11. configure needs `gl.pc`, `egl.pc`, `glu.pc` and `wayland-egl.pc`
  for it.
- `-DFLTK_OPTION_CAIRO_WINDOW=ON` — with `-DFLTK_OPTION_CAIRO_EXT=ON`: build two ways for an
  application to draw with Cairo itself. The first is `Fl_Cairo_Window`, a window that sets up a
  Cairo context for the application's own drawing callback. The second is the "extended"
  support that provides a Cairo context in every `Fl_Window` subclass. FLTK's own drawing does
  not depend on either; both are off by upstream's default.
- `-DFLTK_USE_SYSTEM_LIBJPEG=ON` — with `-DFLTK_USE_SYSTEM_LIBPNG=ON` and
  `-DFLTK_USE_SYSTEM_ZLIB=ON`: link [libjpeg-turbo](#port-libjpeg-turbo), [libpng](#port-libpng)
  and [zlib](#port-zlib) instead of FLTK's bundled copies. This is upstream's default on Linux,
  passed by name.
- `-DFLTK_BUILD_FORMS=ON` — with `-DFLTK_BUILD_FLUID=ON`, `-DFLTK_BUILD_FLTK_OPTIONS=ON`,
  `-DFLTK_OPTION_SVG=ON`, `-DFLTK_OPTION_PRINT_SUPPORT=ON`, `-DFLTK_OPTION_FILESYSTEM_SUPPORT=ON`,
  `-DFLTK_OPTION_LARGE_FILE=ON` and `-DFLTK_USE_PTHREADS=ON`: in that order, build the XForms
  compatibility library, FLUID, `fltk-options`, SVG images, printing, the file chooser's file
  system support, large files and threads. Each is upstream's default, passed by name.
- `-DFLTK_BUILD_TEST=OFF` — with `-DFLTK_BUILD_EXAMPLES=OFF`, `-DFLTK_BUILD_HTML_DOCS=OFF`,
  `-DFLTK_BUILD_PDF_DOCS=OFF` and `-DFLTK_BUILD_FLUID_DOCS=OFF`: build no demo programs,
  examples or Doxygen manuals.

## Notes
A hybrid build requires five X11 libraries: Xfixes, Xrender, Xft, Xcursor and Xinerama.
configure does not switch a feature off when one is absent. It warns about each one whose
headers are missing and then stops. Each library is a port in `depends`, the recipe's list of
the ports this one needs.

`build.sh` writes its own desktop entries for FLUID and `fltk-options` in place of upstream's.
A desktop entry is the small file that puts a program in the application menu. The ones written
here add a `GenericName`, `Keywords` and a `StartupWMClass` to each, and name the second
"FLTK Options". `StartupWMClass` tells the desktop which windows belong to the entry.
`Fl_Window::show(argc, argv)` sets the window class, and so the Wayland app_id, from the
program's file name, and that file name is what `StartupWMClass` names. The icons and the MIME
types the entries name are upstream's, installed by `ninja install`.
