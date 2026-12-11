## About

openMSX is an emulator: a program that imitates another computer so that its software runs on
yours. It imitates the MSX family of home computers, MSX1 to the turbo R. It has a built-in
debugger and an ImGui interface, and is scripted in Tcl.

The package installs C-BIOS, the free MSX system ROMs from upstream's `Contrib/`, so the emulator
starts with no copyrighted ROM.

## Flags

The flags here are variables given to `make`. "Upstream's default, named" means the variable
already has this value when nothing is passed, and the recipe writes it out all the same.

- `INSTALL_BINARY_DIR=/usr/bin` — With `INSTALL_SHARE_DIR=/usr/share/openmsx` and
  `INSTALL_DOC_DIR=/usr/share/doc/openmsx`: the install directories. Upstream installs everything
  into one self-contained directory, `/opt/openMSX`. The share directory is compiled into the
  binary, which reads its machines, extensions and scripts from there, so the same values go to
  `make` and to `make install`.
- `INSTALL_CONTRIB=true` — Installs `Contrib/`, which is C-BIOS. Upstream's default, named.
- `SYMLINK_FOR_BINARY=false` — Changes nothing in this build. `build/install.py` reads this
  setting from `build/custom.mk`, never from the `make` line. It also makes its link to the binary
  (in `/usr/local/bin` or `~/bin`) only for an install with no `DESTDIR`, and this install has
  one.
- `OPENMSX_FLAVOUR=opt` — The generic optimised build, which targets no particular CPU, and
  whose link line strips the binary with `-s`, removing its symbol table. Upstream's default on
  x86-64, named.
- `3RDPARTY_FLAG=false` — Links the system libraries dynamically. `true` links the static
  copies that upstream's `make 3rdparty` downloads and compiles, its route for binary packages.
- `CXXFLAGS="${CXXFLAGS/-O2/-O3} -DNDEBUG"` — The C++ compiler options. The makefile starts
  `CXXFLAGS` empty and never reads the environment, so the tree's flags go on the `make` line.
  There they replace every `CXXFLAGS +=` in the makefile, the opt flavour's
  `-O3 -DNDEBUG -fomit-frame-pointer` among them, so this value carries the first two back. GCC
  omits the frame pointer at `-O3` on x86-64 without the third.
- `LDFLAGS="${LDFLAGS//-Wl,/}"` — The linker options. The makefile also starts `LDFLAGS` empty,
  and treats it as a list of linker arguments, putting `-Wl,` before each word. `-Wl,` is the
  prefix that makes the compiler pass an option on to the linker. The tree's flags are passed
  without their own `-Wl,` prefix, so each comes out as one `-Wl,` argument.
- `INSTALL_VERBOSE=false` — The install prints neither its opening line nor the closing notice
  about where to put MSX system ROMs.

## Notes

openMSX's probe, the test its build runs to find each library, asks `sdl2-config` for SDL's flags
and has no other route. The tree has no `sdl2-config` ([sdl2-compat](#port-sdl2-compat) removes
it). `build.sh` therefore writes a shim, a small stand-in script of that name, into
`$SRC_ROOT/sdl-shim`, first on `PATH`. It answers `--cflags`, `--libs` and `--version` from
`pkg-config`, which reads sdl2-compat's `Provides: sdl2`. The shim is never installed.

Beyond the emulation core, the probe builds every component whose libraries it finds:

- the OpenGL renderer, through [glew](#port-glew);
- LaserDisc video, through [libogg](#port-libogg), [libvorbis](#port-libvorbis) and
  [libtheora](#port-libtheora);
- ALSA MIDI, through [alsa-lib](#port-alsa-lib).

Each of those libraries is in `depends`, which is all that keeps a component from being left out
with no error.

Upstream ships no desktop entry, the file that puts a program in the menu, and installs its icons
only under its share directory. `build.sh` writes the entry, with `StartupWMClass=openmsx` because
SDL's Wayland app_id, the name the window reports to the desktop, is the executable's name. It
also installs the logo in six sizes into the hicolor theme.

A serial port opened at a rate with no standard `B` constant runs at the nearest standard rate.
Linux sets an arbitrary rate through `termios` fields that glibc exposes and musl does not, so
`serial-baud-musl.patch` gives the port the path openMSX takes on other Unix systems.
