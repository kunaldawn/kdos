## About

DOSBox Staging is an emulator: a program that imitates another computer so that its software runs
on yours. It imitates an IBM PC compatible running DOS, with its sound cards and graphics
adapters. You use it to play DOS games and run old DOS software.

It is written for SDL 2, a library that gives a program its window, input and sound. KDOS has
SDL 3, so here it is drawn by [sdl2-compat](#port-sdl2-compat), which offers the SDL 2 interface
on SDL 3. Music for the Roland MT-32 sound module comes from [libmt32emu](#port-libmt32emu) and
General MIDI from [fluidsynth](#port-fluidsynth). Both need data the player supplies: the Roland
ROMs, and a SoundFont, a file of instrument sounds.

## Flags

- `-DCMAKE_SKIP_RPATH=ON` — Write no run path, the list of directories stored in a program where
  it looks for its shared libraries. Upstream sets `$ORIGIN/lib`, a `lib/` directory beside the
  binary for its bundled vcpkg libraries, and a system install does not have that directory.
- `-DHAVE_PTHREAD_SETNAME_NP=1` — Answer in advance the check configure makes for
  `pthread_setname_np`, the function that gives a thread a name. Configure is the step that
  inspects the system before compiling.
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS builds with,
  declares the function in `pthread.h` only under `_GNU_SOURCE`, which the check does not define.
  The check therefore fails although the function is there, and the emulator's threads would go
  unnamed.
- `-DCMAKE_DISABLE_FIND_PACKAGE_Git=ON` — Do not look for git. With git found, configure runs
  `git rev-parse` in the source directory, which is an unpacked archive and no checkout. Without
  git the build hash reads `?`.
- `-DIS_PRESET_USED=TRUE` — Silence a warning. Upstream builds only through its CMake presets,
  its named sets of options, and warns when none is used. Every preset sets this variable, so
  setting it here stops the warning.
- `-DUSE_SYSTEM_LIBS=ON` — Find opusfile through pkg-config, as upstream's Linux presets do,
  instead of as the `OpusFile` CMake package vcpkg writes. It is the variable's only effect; every
  other library is found the same way either way.
- `-DOPT_TESTS=OFF` — No GTest suite, which upstream builds by default.
- `-DOPT_DOCUMENTATION=OFF` — No offline MkDocs manual. It is upstream's default.
- `-DOPT_DEBUGGER=OFF` — No built-in DOS debugger. It is upstream's default.
- `-DOPT_OPENGL=ON` — The OpenGL renderer, upstream's default.
- `-DOPT_MT32EMU=ON` — Roland MT-32 emulation through libmt32emu, upstream's default.
- `-DOPT_MANYMOUSE=ON` — ManyMouse, which reads several mice separately for the two-player modes of
  The Settlers I and II. It is upstream's default.
- `-DOPT_XINPUT=OFF` — ManyMouse reads the mice through evdev, the kernel's interface to input
  devices, and not through the X Input protocol. It is upstream's default.

## Notes

[libslirp](#port-libslirp), for the emulated network card, is loaded at run time.

Upstream installs its resources (the shaders, mapper files, FreeDOS code pages and the rest) into
`/usr/share/dosbox-staging/resources/`. That is one level below the `/usr/share/dosbox-staging`
its resource search looks in. The search finds no shaders there and aborts the emulator at start.
No configure variable moves one without the other, so `build.sh` moves the tree up a level after
the install.

Before that move it removes the `translations` directory; the interface falls back to its
built-in English messages.

Upstream's menu entry is replaced by an English one with a `TryExec` and a `StartupWMClass`. The
second tells the desktop which window belongs to the entry, by the name the window reports on
Wayland, its app_id. That app_id is `org.dosbox_staging.dosbox_staging`, set through SDL's app-id
hint. The icon of that name is upstream's hicolor set, a scalable SVG and PNGs from 16 to 1024
pixels.
