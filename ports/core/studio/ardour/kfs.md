## About

Ardour is a digital audio workstation: a program for recording, editing and mixing music on many
tracks at once. It works with both audio and MIDI, hosts LV2 plugins (an open format for audio
effects and instruments), and automates a mix.

Ardour draws its interface with YTK, a fork of GTK 2 that it keeps in its own source tree. YTK's
only Linux back end is X11, so Ardour runs as an Xwayland window. Xwayland is the X server that
KWin starts for programs that cannot talk to Wayland themselves.

The build tool is waf, which `build.sh` runs as `python3 ./waf`. The installed program and its
files carry the major version in their names (`ardour9`).

## Flags

- `--configdir=/etc` — where system-wide configuration files go. This is waf's name for the
  directory, the counterpart of `--sysconfdir` in other build systems.
- `--optimize` — make an optimised build. Without it, Ardour's waf makes a debug build. A debug
  build that is not also given `--keepflags` empties the exported `CFLAGS` and `CXXFLAGS`, so the
  compiler flags the KDOS tree sets would not reach the compiler.
- `--freedesktop` — build the freedesktop.org MIME type and desktop files, which describe Ardour's
  file type and its application menu entry to the desktop. With this switch, the configure step
  runs `itstool --version` and stops unless it finds itstool 2 or later. itstool is not in
  `depends`; the `30_foundation` phase installs it.
- `--no-phone-home` — do not contact ardour.org at start-up for announcements.
- `--no-nls` — build no translations. The package is English only under the
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy).
- `--with-backends=jack,alsa,pulseaudio,dummy` — which audio back ends to build. JACK, ALSA and
  PulseAudio are three interfaces a Linux program can play and record sound through, and the
  dummy back end needs no device. On KDOS, PipeWire serves all three real ones (see
  [JACK programs on the host](../../../../docs/kdos/03-architecture/session.md#jack-programs-on-the-host)).
- `--libjack=link` — link the JACK back end directly against `libjack`, which the
  [pipewire](#port-pipewire) port provides. The `weak` setting loads the library at run time
  instead. `link` is also what `auto` picks on Linux, and the configure step's `jack_port_rename()`
  check runs only in this mode.
- `--cxx17` — compile as C++17 (`-std=c++17`). GCC 16 compiles C++ as C++20 by default. C++20
  gives a `u8"..."` literal the type `const char8_t[]`, which converts to neither `std::string`
  nor `const char *`, and Ardour's sources assign such literals to both (see
  [`u8` literals under C++20](../../../../docs/kdos/05-developer/build-troubleshooting.md#u8-literals-under-c20)).
- `--no-execstack` — do not link with `-z execstack`, the linker option that marks a program's
  stack as executable. Ardour's waf adds it on Linux by default, and the package lint refuses an
  executable stack (see
  [what the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)).
  Upstream's help text warns that this may break some plugins.
- `--noconfirm` — ask no questions during the build.

## Patches

- `musl.patch` — Changes the three `#ifdef HAVE_GNU_FTW` tests in `libs/tk/ytk/gtksearchenginesimple.c`, the file search of YTK's file chooser, so that they also require `FTW_ACTIONRETVAL`. YTK's hard-coded `config.h` defines `HAVE_GNU_FTW` on every system but macOS and NetBSD. The `nftw()` of musl, the C library KDOS is built on, has none of glibc's `FTW_ACTIONRETVAL`, `FTW_STOP` and `FTW_SKIP_SUBTREE`. With the patch the search uses the plain `nftw()` return values there.

## Notes

`build.sh` adds two files after the install. It installs upstream's manual page `ardour.1` as
`ardour9.1`, so that it matches the program's installed name. It also writes its own desktop
entry, `ardour9.desktop`, with `StartupWMClass=Ardour-<version>`. A desktop entry is the file that
puts a program in the application menu, and its `StartupWMClass` line says which windows belong to
that program.

Ardour's main window sets no X11 window class of its own, so it takes the program's, from the
executable `ardour-<version>`: `ardour-<version>` as the instance name and `Ardour-<version>` as
the class. KWin matches an X11 window to an entry by comparing `StartupWMClass` with the instance
name, ignoring case. Ardour's other windows set the class `Ardour` with an instance name of their
own (`ardour_mixer`, `ardour_plugin_editor` and so on), which no entry names.
