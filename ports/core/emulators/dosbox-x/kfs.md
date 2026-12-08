## About

DOSBox-X is an emulator: a program that imitates another computer so that its software runs on
yours. It imitates an x86 PC for DOS software and for Windows 3.x and 9x, and also the NEC PC-98
and the PCjr and Tandy machines. It aims to emulate the hardware of the period accurately rather
than only what games need.

Its front end, the part that opens the window and reads the keyboard, is written for the SDL 2
library. The port builds it on [sdl2-compat](#port-sdl2-compat), which offers the SDL 2 interface
on SDL 3.

## Flags

Several bullets end with "upstream's default, named". That means the option already has this value
when nothing is passed, and the recipe writes it out all the same.

- `--enable-sdl2` — Builds against SDL 2, here [sdl2-compat](#port-sdl2-compat). Without it
  configure, the script that inspects the system before compiling, looks for SDL 1.x first and
  takes SDL 2 only when that is missing. The SDL 3 build, `--enable-sdl3`, asks for a newer SDL 3
  than the [sdl3](#port-sdl3) port.
- `--disable-x11` — No X11 integration: the XKB keyboard-layout lookup and the XRandR queries
  through Xlib. Configure also leaves it out by itself when SDL's `SDL_config.h` defines no X11
  video driver.
- `--enable-opengl` — With `--enable-freetype`, `--enable-printer`, `--enable-screenshots` and
  `--enable-xbrz`: OpenGL output through [libglvnd](#port-libglvnd), the TrueType console through
  [freetype2](#port-freetype2), printer emulation, PNG screenshots and the xBRZ scaler. All are
  upstream's defaults, named.
- `--enable-avcodec` — Video capture through [ffmpeg](#port-ffmpeg)'s libavcodec. Upstream's
  default, named.
- `--enable-libfluidsynth` — With `--enable-alsa-midi` and `--enable-mt32`: three ways to play
  MIDI music. They are General MIDI through [fluidsynth](#port-fluidsynth), MIDI out through
  [alsa-lib](#port-alsa-lib), and the MUNT MT-32 emulation compiled from its copy in
  `src/libs/mt32`. Upstream's defaults, named.
- `--enable-libslirp` — User-mode networking for NE2000, the emulated network card, through
  [libslirp](#port-libslirp), which needs no privileges. Upstream's default, named.
- `--enable-dynamic-core` — With `--enable-dynrec`: the dynamic CPU cores, which translate the
  emulated processor's code into the host's while it runs. The first flag allows all of them, the
  x86-64 one among them; the second is the portable recompiling core. Upstream's defaults, named.

## Notes

The tag archive carries no `configure` script. `build.sh` therefore runs upstream's
`./autogen.sh` first, which generates it, and that is why [autoconf](#port-autoconf) and
[automake](#port-automake) are in `depends`.

Every optional library is found by a probe, a small test configure runs. When the library is
missing the probe drops the feature, at most with a warning. That covers the libraries above, and
also these:

- [sdl2-net](#port-sdl2-net), for the modem and IPX emulation;
- [libpcap](#port-libpcap), for Ethernet pass-through to the host;
- [duktape](#port-duktape), the ECMAScript engine `sdlmain.cpp` starts a heap of.

Each is in `depends`, which is all that keeps the feature in the build.

`build.sh` deletes every interface translation in `/usr/share/dosbox-x/languages` but
`en_US.lng`; DOSBox-X falls back to its built-in English strings. These `.lng` files are not
message catalogs, so the package-wide English-only rule (see
[Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
does not reach them, and the recipe removes them itself.

Upstream installs its icon as SVG, in `hicolor/scalable`.

Upstream's desktop entry, the file that puts the program in the menu, is replaced. Its
`StartupWMClass`, the key that matches a window to the entry by the window's Wayland app_id, ends
in a space, which no app_id matches. SDL's Wayland app_id is the executable's name, `dosbox-x`.
