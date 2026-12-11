## About

Hatari is an emulator: a program that imitates another computer so that its software runs on
yours. It imitates the Atari ST, STE, TT and Falcon computers, and has a built-in debugger and
disassembler.

It is written for SDL 2, a library that gives a program its window, input and sound. Here it is
drawn by [sdl2-compat](#port-sdl2-compat), which offers the SDL 2 interface on SDL 3. The port
also installs the Hatari UI, `hatariui`, a Python GTK 3 front end for configuring and controlling
the emulator.

Hatari carries no TOS, the Atari's operating system in ROM. The player supplies a TOS or EmuTOS
image, and when none loads Hatari opens its settings dialog to choose one.

## Flags

- `-DCMAKE_DISABLE_FIND_PACKAGE_X11=ON` — Do not look for X11. Its one use is in `control.c`,
  which moves the emulator's SDL window inside the Hatari UI's window (reparenting) through Xlib.
  That code is compiled only when SDL's `SDL_config.h` also defines `SDL_VIDEO_DRIVER_X11`, which
  sdl2-compat's does not. With X11 found, the binary would link libX11 for code that is never
  compiled. The Hatari UI runs the emulator in a window of its own either way.
- `-DCMAKE_DISABLE_FIND_PACKAGE_CapsImage=ON` — Do not look for the closed CAPS library, which
  reads IPF, RAW and CTR disk images. It is not a port.
- `-DENABLE_MAN_PAGES=ON` — Build and install the manual pages. Upstream turns this on only when it
  finds `gzip`, which compresses each page. Naming the option makes a missing `gzip` a build
  failure rather than a package without manual pages.
- `-DENABLE_WERROR=OFF` — Do not compile with `-Werror`, the compiler option that turns every
  warning into an error. Unset, the option is already off.

## Notes

Every optional library is in `depends`, because the build finds each one or leaves its feature
out without an error:

- [zlib](#port-zlib), for zipped disk images;
- [libpng](#port-libpng), for screenshots and AVI frames;
- [readline](#port-readline), for the debugger's history;
- [portmidi](#port-portmidi), for MIDI;
- [capstone](#port-capstone), for the disassembler;
- [eudev](#port-eudev), for the media-change detection of the NatFeats SCSI driver, which watches
  the host's block devices.

The Hatari UI is built only when a probe, a small test run while configuring, imports GTK 3 from
Python. [python3-gobject](#port-python3-gobject) and [gtk3](#port-gtk3) in `depends` provide
that. A failed probe is not an error: the configure summary only reports `python Gtk` as not
found. So `build.sh` checks that `hatariui` was installed. Without it the menu entry `build.sh`
writes for it would name a program that is not there.

Both menu entries are replaced for `StartupWMClass`, the key that matches a window to its entry by
the name the window reports on Wayland, its app_id. Hatari sets SDL 2's `SDL_VIDEO_X11_WMCLASS` to
`hatari` with `setenv()` in `main()`. That is after sdl2-compat has carried the environment's
SDL 2 variables over to SDL 3, so SDL 3 takes the executable's name, also `hatari`, as the Wayland
app_id. The Hatari UI is PyGObject with no application id, so GTK takes the program name, the
script's base name, `hatariui.py`.
