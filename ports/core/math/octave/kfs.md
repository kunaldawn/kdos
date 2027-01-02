## About
[GNU Octave]{.idx} is a language for numerical computing that is mostly compatible with MATLAB. It has a
terminal shell and a desktop, `octave --gui`. Figures are drawn by Qt or by [gnuplot](#port-gnuplot).

## Flags
- `--disable-java` — No Java interface.
- `--with-blas=-lopenblas`, `--with-lapack=-lopenblas` — [openblas](#port-openblas) has both, and configure does not
  search.
- `--with-openssl` — Takes the `hash` function's routines from OpenSSL.
- `--without-fltk` — The Qt figures replace it.
- `--without-x`, `--with-wayland-client` — Octave looks for the display through Wayland. Built with neither library,
  it never starts its desktop.

## Patches
- `abs.patch` — Alpine's. Adds `abs` for the unsigned and small integer types to the code that prints
  integer arrays.

## Notes
- **A missing library is only a warning.** `build.sh` therefore checks `config.h` for each one. When you add
  a library to `depends`, add its `HAVE_` name to that loop.
- **The entry is ours**, and its file name must be the window's app id, `org.octave.Octave`, or the window
  has no icon. `app-id.patch` sets that name before the welcome window opens.
