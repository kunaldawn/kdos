## About
openMSX emulates the MSX home computers, from MSX1 to the turbo R, and is scripted in Tcl. It
carries C-BIOS, free MSX system ROMs, so it starts without one of your own.

## Flags
- `INSTALL_BINARY_DIR=/usr/bin`, `INSTALL_SHARE_DIR=/usr/share/openmsx` — The default is
  `/opt/openMSX`. The share directory is compiled in, so give the same values to `make` and
  `make install`.
- `SYMLINK_FOR_BINARY=false` — Has no effect on the `make` line, or on an install with `DESTDIR`.
- `3RDPARTY_FLAG=false` — Link the system's libraries, not static copies that upstream downloads.
- `CXXFLAGS="${CXXFLAGS/-O2/-O3} -DNDEBUG"` — The makefile ignores the environment, and this value
  replaces its own flags.
- `LDFLAGS="${LDFLAGS//-Wl,/}"` — The makefile adds `-Wl,` to each word, so the tree's own is taken
  off.

## Notes
The build asks only `sdl2-config` for SDL, and the tree has none. `build.sh` writes a stand-in that
asks `pkg-config`, first on `PATH`, and never installs it.

A component whose library is missing is left out with no error. Keep [glew](#port-glew), libogg,
libvorbis, libtheora and alsa-lib in `depends`.

musl has no way to set an arbitrary serial rate. With `serial-baud-musl.patch`, a port opened at an
odd rate runs at the nearest standard one.
