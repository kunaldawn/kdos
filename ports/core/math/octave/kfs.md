## About
[GNU Octave]{.idx} is a programming language for numerical computing, largely compatible with
MATLAB. It has an interpreter for the terminal and a Qt 6 desktop (`octave --gui`) with a
QScintilla editor, a variable browser and plot windows.

Octave calls the part that draws figures a graphics toolkit, and this build has two. The `qt`
toolkit, an OpenGL widget, draws figures and prints them to PDF, EPS and SVG through
[gl2ps](#port-gl2ps). [gnuplot](#port-gnuplot) is the second graphics toolkit, run as a separate
program.

## Flags
- `--enable-shared` — builds Octave's own libraries (`liboctave`, `liboctinterp`, `liboctgui`) as
  shared libraries, which is upstream's default. Compiled `.oct` extensions link them.
- `--disable-rpath` — writes no run path into the libraries and programs. A run path is a list of
  directories, stored in a program, where the loader searches for its shared libraries. Here
  everything is found in `/usr/lib`.
- `--disable-java` — leaves out the Java interface (`javaObject`, `javaMethod` and the rest), so
  the build does not look for a JDK, the Java development kit.
- `--enable-openmp` — with `--enable-fftw-threads`, `--enable-rapidjson` and `--enable-readline`:
  these turn on OpenMP threading, multi-threaded FFTW, `jsondecode`/`jsonencode` through
  [rapidjson](#port-rapidjson), and command-line editing through [readline](#port-readline). Each
  is upstream's default. The switch only lets configure look for the library. A missing library is
  still a warning, and the `config.h` check in the Notes is what stops the build.
- `--with-qt=6` — builds the GUI against Qt 6.
- `--with-blas=-lopenblas` — with `--with-lapack=-lopenblas`: takes BLAS and LAPACK, the standard
  linear algebra routines, from [openblas](#port-openblas), which provides both, instead of
  letting configure search for a library.
- `--with-magick=GraphicsMagick++` — makes `imread`, `imwrite` and `imfinfo` work through
  [graphicsmagick](#port-graphicsmagick)'s C++ library. It is upstream's default, named outright.
- `--with-openssl` — uses the MD5 and SHA routines of libcrypto, OpenSSL's cryptography library,
  for Octave's `hash` function.
- `--without-fltk` — builds no FLTK graphics toolkit. The Qt toolkit takes its place.
- `--without-x` — with `--with-wayland-client`: Octave talks to the display through the Wayland
  client library instead of Xlib, so its own code links no Xlib. The `octave` launcher connects to
  the display to decide whether the GUI can start, and runs `octave-cli` with "disabling GUI
  features" when it cannot. Built with neither library, it finds no display and never starts the
  GUI. The interpreter reads the screen's size and resolution (the root figure's `screensize` and
  `screenpixelsperinch`) the same way.

## Patches
- `abs.patch` — adds `abs` overloads for the unsigned and narrow integer types (`unsigned int`, `unsigned long`, `unsigned long long`, `unsigned short`, `unsigned char`, `signed char` and `short`) to `libinterp/corefcn/pr-output.cc`. An overload is a further version of a function for another argument type. They go ahead of the template that prints integer arrays and calls an unqualified `abs`, one written with no namespace in front, on each element's value. The patch is Alpine's, which describes it only as needed on Alpine.

## Notes
Octave's configure answers a missing optional library with a warning and builds without the
functions that library backs. To catch that, `build.sh` checks `config.h` after the configure. It
looks for the `HAVE_` macro of each library in its loop and stops on the first that is missing.
The loop covers:

- [suitesparse](#port-suitesparse) (UMFPACK, CHOLMOD, CXSparse, KLU, SPQR, for sparse algebra)
- [arpack-ng](#port-arpack-ng) (`eigs`)
- [qrupdate](#port-qrupdate)
- [fftw](#port-fftw) in both precisions
- [glpk](#port-glpk)
- [qhull](#port-qhull) (`convhulln`, `delaunayn`)
- [sundials](#port-sundials) with KLU (`ode15s`, `ode15i`)
- [hdf5](#port-hdf5) (`save -hdf5`)
- GraphicsMagick
- [libsndfile](#port-libsndfile) and [portaudio](#port-portaudio) (`audioread`, `audioplayer`)
- [curl](#port-curl) (`urlread`, `webread`)
- RapidJSON, QScintilla, gl2ps, Qt 6, OpenGL, FreeType, Fontconfig and readline

A dependency added to `depends` without a line in that loop can be dropped by the configure
unnoticed.

The tarball carries the manual already built, as Info, HTML, PDF and a Qt help collection, and it
is installed as it is. `build.sh` checks that `octave.info` and the `octave-gui` program were
installed. It removes the test files under `/usr/share/octave/<version>/etc/tests`.

The desktop entry, the file that lists a program in the application menu, is KDOS's own.
`build.sh` writes it over upstream's so that it carries `StartupWMClass=org.octave.Octave`. The
file is named after that value, because the desktop file name is the only name KWin looks a
window's icon up by.

That desktop file name is also every Octave window's Wayland app id, the name a window gives the
compositor to say which application it belongs to. Upstream sets it in the main window's
constructor. By then the first-run welcome wizard has already opened under the executable's name,
`octave-gui`, so the wizard's window would match no entry and show no icon. `app-id.patch` sets
the name when the application object is made, before any window exists.
