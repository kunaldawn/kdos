## About

Mupen64Plus is a Nintendo 64 emulator: a program that imitates that games console so that its
games run on your computer. It is made of a core library and plugins that the core loads at run
time.

The port builds upstream's source bundle, one `make` per component:

- the core;
- the `mupen64plus` console front end, the program you start;
- the SDL audio and SDL input plugins;
- the high-level-emulation RSP plugin;
- two video plugins, Rice and Glide64mk2.

The front end has no ROM browser. It is started with a ROM file, a copy of a game cartridge, so
its desktop entry, the file that tells the desktop about a program and the file types it opens, is
hidden from the menu and serves only to open N64 ROM images.

## Flags

The flags here are variables given to `make`. Several bullets end with "upstream's default,
named": the variable already has this value when nothing is passed, and the recipe writes it out
all the same.

- `CC="gcc -std=gnu11"` — With `export CFLAGS="${CFLAGS/-std=gnu11/}"`: the tree's C standard
  moves from `CFLAGS`, the options for the C compiler, into the C compiler's command. The Rice and
  Glide64mk2 makefiles append `CFLAGS` to `CXXFLAGS`, the options for the C++ compiler. A
  `-std=gnu11` left in `CFLAGS` therefore reaches every C++ compile, where `cc1plus` warns that
  the option is not valid for C++. The makefiles assign `CC` themselves, so it is given on the
  `make` line, which overrides them. `CFLAGS` is exported rather than given there, because a
  `CFLAGS` on the `make` line would replace every `CFLAGS +=` in the makefile (see
  [C flags handed to the C++ compiler](../../../../docs/kdos/05-developer/build-troubleshooting.md#c-flags-handed-to-the-c-compiler)).
- `PLUGINDIR=/usr/lib/mupen64plus` — Where the plugins are installed and, in the console front
  end, the directory it searches for them by default. The same value is given to every component
  so the two agree.
- `SHAREDIR=/usr/share/mupen64plus` — Where the shared data files are installed, and where the
  core and front end look for them. The files are the core's ROM database `mupen64plus.ini`, its
  OSD font and cheat list, and the plugins' `.ini` files.
- `SDL_CFLAGS` — With `SDL_LDLIBS`: the compiler and linker options for SDL. Every makefile asks
  `sdl2-config` for SDL unless both are given, and the tree has no `sdl2-config`
  ([sdl2-compat](#port-sdl2-compat) removes it), so `pkg-config` answers them.
- `GL_CFLAGS=` — With `GL_LDLIBS`, set per component by `_gl`, a function in `build.sh`: OpenGL is
  linked as `-lOpenGL`, libglvnd's vendor-neutral GL, which needs no GLX. The GL context is SDL's,
  made through EGL on Wayland. Glide64mk2 alone links `-lGL`. It calls ARB and EXT extension entry
  points by name, which libglvnd's `libGL` exports and `libOpenGL` does not.
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS builds with,
  binds every symbol when the plugin is loaded, so against `libOpenGL` the plugin does not load at
  all.
- `MINIZIP_CFLAGS` — With `MINIZIP_LDLIBS`: where to find minizip. The core includes `<unzip.h>`,
  while minizip's pkg-config file names the include directory above `minizip/`, which its other
  consumers need for `<minizip/unzip.h>`. `MINIZIP_CFLAGS` names the `minizip/` directory itself.
  Given either variable, the makefile asks pkg-config for neither, so `MINIZIP_LDLIBS` is given
  too.
- `OSD=1` — The core's OpenGL on-screen display, drawn with FreeType and GLU. Upstream's default,
  named.
- `VULKAN=1` — The Vulkan support of the core's default video extension, through
  [vulkan-loader](#port-vulkan-loader). Upstream's default, named.
- `NETPLAY=0` — No netplay, which is play with other people over a network. Upstream's default,
  named; netplay links SDL2_net, which is not in `depends`.
- `HIRES=1` — Glide64mk2's high-resolution texture packs and texture filters (GlideHQ). Upstream's
  default, named.
- `PIE=1` — Compiles the console front end with `-fPIE` outright, as a position-independent
  executable. Without it the makefile decides by searching `$(CC) -v` for `enable-default-pie`.
- `LDCONFIG=true` — The core's install target runs `ldconfig`, the tool that rebuilds the cache of
  shared libraries, on `$(DESTDIR)$(LIBDIR)`. The command `true`, which does nothing, takes its
  place: the package is staged in `$PKG` and the library cache is the installer's business.

## Patches

- `fix-null-usage.patch` — Passes `(uintptr_t)0` instead of `(uintptr_t)NULL` as the window handle of `grSstWinOpenExt` and `grSstWinOpen` in Glide64mk2's `Main.cpp`, so the plugin compiles. musl defines `NULL` in C++ as a pointer constant, and C++ will not cast it to the integer handle.

## Notes

The audio plugin has two resamplers, the code that converts sound from one sample rate to another:
libsamplerate and speexdsp. It finds them by a pkg-config probe that drops the resampler with only
a warning when the library is missing. Both libraries are in `depends`, and that is all that keeps
the `src-*` and `speex-*` resamplers in the plugin.

Upstream's desktop entry is replaced by one written in `build.sh` that carries
`StartupWMClass=mupen64plus`. That key matches a window to its entry by the window's Wayland
app_id, and the core's SDL window takes the executable's name as its app_id.
