## About

GLEW, the OpenGL Extension Wrangler, is a library that helps a program use OpenGL, the standard
interface for drawing with a graphics card. GLEW finds out at run time which OpenGL version and
extensions (optional features) the current context offers and loads their entry points, the
addresses of the functions to call. A context is the OpenGL state a program draws with. A program
calls `glewInit()` once and then uses the functions as if they were linked.

The port also installs two programs:

- `glewinfo` prints every extension and entry point the driver supports.
- `visualinfo` lists the visuals and framebuffer configurations.

Games and emulators written against GLEW link it.

## Flags

- `-DBUILD_UTILS=ON` — Builds `glewinfo` and `visualinfo`. This is upstream's default.
- `-DGLEW_X11=ON`, `-DGLEW_EGL=OFF` — Builds the GLX variant of the library. GLX and EGL are
  interfaces that connect OpenGL to a window system: GLX to X11, EGL to Wayland and others.
  `GLEW_EGL` swaps GLX for EGL under the same soname, the name programs record for a shared
  library, so one build serves one of them. KDOS builds the GLX one because it is the build the
  programs that use GLEW are written against. Function lookup goes through libglvnd's dispatch and
  resolves under an EGL context too. However, `glewInit()` returns `GLEW_ERROR_NO_GLX_DISPLAY`
  when no GLX display is current, so a program that treats that error as fatal has to run as an
  X11 client under Xwayland.
- `-DGLEW_OSMESA=OFF`, `-DGLEW_REGAL=OFF` — Builds neither the OSMesa (off-screen Mesa) nor the
  Regal variant. Both are upstream's defaults, named here.
- `-DOpenGL_GL_PREFERENCE=GLVND` — Tells CMake's `FindOpenGL` to take the
  [libglvnd](#port-libglvnd) libraries, `libOpenGL` and `libGLX`, rather than the legacy `libGL`.
  The link line names those two with libX11 and libXext. The tree links with `--as-needed`, which
  keeps only the libraries a program really uses, and `libGLX.so.0` is the one that stays a
  run-time dependency, since GLEW resolves every GL entry point through `glXGetProcAddressARB`.

## Notes

GLEW's CMake project is in `build/cmake`, not at the top of the tree, so `build.sh` changes into
that directory first. The recipe uses the CMake project rather than the top-level `Makefile`
because it installs into `lib` rather than `lib64` and writes a `glew.pc` with the real library
directory. A `.pc` file is what `pkg-config` reads to tell another build how to compile and link
against a library.

The installed `glew.pc` says `Requires: glu`, so [glu](#port-glu) is in `depends`. The GLEW
library itself is compiled with `GLEW_NO_GLU` and links no GLU. The dependency is there because,
without `glu.pc` in the root, every consumer's `pkg-config glew` would fail.
