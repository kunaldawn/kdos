## About

VICE emulates the 8-bit Commodore machines, so their programs and games run on a PC. Each
machine is its own program: the C64 (`x64sc`), the C64 with a SuperCPU and the C64 DTV, the C128,
the VIC-20, the Plus/4, the PET and the CBM-II. It also includes `vsid`, a player for C64 SID
music files.

The port uses VICE's SDL 2 front end, whose menus are drawn inside the emulated screen. SDL is a
library that gives a program its window, input and sound; here [sdl2-compat](#port-sdl2-compat)
provides the SDL 2 interface on SDL 3's Wayland driver.

The machines' ROMs are installed with the emulators. They are one of the exemptions in
[What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source).

## Flags

- `DOS2UNIX=true` — Answers the check that configure, the script that prepares the build, makes
  for `dos2unix`; it refuses to run without one. Only the targets that make distribution archives
  use the tool, never a build, so `true` stands in for it. The other tool configure requires,
  [xa](#port-xa), is real: it assembles the PSID player that `vsid` loads into the emulated
  machine.
- `--enable-sdl2ui` — Builds the SDL 2 front end, one of the four configure offers. The GTK 3
  front end would put an X11 child window under its OpenGL view.
- `--with-sdlsound` — This switch and `--with-alsa`, `--with-pulse`, `--with-flac`, `--with-vorbis`,
  `--with-mpg123`, `--with-lame`, `--with-png`, `--with-gif`, `--with-resid` and `--with-fastsid`
  name every sound path and codec. Some, FLAC among them, are off unless named, and a named
  library that configure cannot find stops it with an error. Between them they give: sound
  through SDL, ALSA or PulseAudio (served by pipewire-pulse); FLAC and Ogg Vorbis for recording
  sound and, with mpg123, for the audio files the sampler reads; LAME for MP3 recording; PNG and
  GIF screenshots; and the reSID and FastSID sound chip engines.
- `--without-oss` — Builds no OSS sound. OSS is not on this system.
- `--without-libcurl` — Leaves out libcurl, which serves only the WIC64, a userport Wi-Fi module
  that reaches the internet. configure's default is on, and it stops with an error when libcurl
  is missing.
- `--without-portaudio` — Leaves out PortAudio, the sampler's only live input from the host's
  capture device, so the sampler reads audio files only. VICE's ALSA driver is sound output
  alone.
- `--enable-midi` — Builds MIDI through the ALSA sequencer.
- `--disable-realdevice` — Builds no access to real Commodore peripherals through OpenCBM, which
  needs a device this image does not carry.
- `--disable-ethernet` — Builds no emulation of the Ethernet cartridges, which needs root access
  to a network device.
- `--disable-html-docs`, `--disable-pdf-docs` — Build neither the HTML nor the PDF manual.
- `-g0` — Tells the compiler to write no debugging information. It is appended to `CFLAGS` and
  `CXXFLAGS` on both `make` lines. configure puts its own `-g -O3` into `AM_CFLAGS`, which comes
  ahead of `CFLAGS` on the compile line, so `-g0` cancels the `-g`. `${CFLAGS/-O2/-O3}` keeps
  upstream's `-O3`, which the tree's `-O2` would otherwise override.

## Notes

The SDL front end writes its log to `vice.log` in `~/.local/state/vice` and does not survive
failing to open it. An emulator started on an account without that directory therefore crashes
before its window appears. `sdl-create-state-dir.patch` makes the SDL front end create the
directory at start-up, beside the cache and configuration directories, as the GTK 3 front end
does.

configure refuses any `--enable-` or `--with-` switch it does not list itself, so the usual
`--disable-static` is not passed.

The SDL front end installs no icons or menu entries, so `build.sh` provides them. It installs the
PNG icons from `data/common` and writes one entry per machine. `x64sc` and `xcbm5x0` have no icon
of their own and share their family's. Each emulator is its own program, and SDL's Wayland
app_id, the name a window reports to the desktop, is the executable's name.
