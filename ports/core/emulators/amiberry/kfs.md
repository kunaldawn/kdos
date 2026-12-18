## About

Amiberry is an emulator: a program that imitates another computer so that its software runs on
yours. It imitates the Commodore Amiga, from the A500 to the A4000 and the CD32. You use it to run
Amiga games and programs.

It is built on SDL 3, a library that gives a program its window, input and sound, and it draws its
own interface with ImGui. It boots WHDLoad game archives directly; WHDLoad is the Amiga tool that
runs a game from a hard disk. The package also installs the free replacement ROMs from AROS for
Kickstart, the Amiga's built-in system software, so it starts an Amiga with no ROM of the user's
own. Rendering is desktop OpenGL through libglvnd.

## Flags

Several bullets below end with "upstream's default, named". That means the option already has this
value when nothing is passed, and the recipe writes it out all the same.

- `-D_LARGEFILE64_SOURCE` — Added to `CFLAGS` and `CXXFLAGS`, the options handed to the C and C++
  compilers. Amiberry's `zfile.cpp` and the bundled CAPS image library call the `*64` file
  functions (`fopen64`, `fseeko64`, `ftello64`).
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS builds with,
  declares them only under this macro.
- `-DUSE_OPENGL=ON` — With `-DUSE_GLES=OFF` and `-DUSE_VULKAN=OFF`: draw with desktop OpenGL,
  through [libglvnd](#port-libglvnd) and [mesa](#port-mesa), and with neither OpenGL ES nor
  Vulkan. These are upstream's defaults, named; upstream calls its Vulkan renderer experimental
  and exclusive of OpenGL.
- `-DUSE_JIT=ON` — The 68k JIT recompiler, for x86_64 and AArch64. It translates the Amiga
  processor's code into the host processor's code while the program runs. Upstream's default,
  named.
- `-DUSE_PCEM=ON` — The PCem code that emulates the x86 bridgeboards. Upstream's default, named.
- `-DUSE_PPC=ON` — With `-DUSE_QEMU_PPC=ON`: support for the PowerPC accelerator boards and for
  the QEMU-UAE PowerPC plugin that runs their CPU. The plugin itself is not a KDOS port, so you
  can configure a PowerPC board but it has no CPU to run.
- `-DUSE_LIBSERIALPORT=ON` — With `-DUSE_LIBENET=ON`, `-DUSE_PORTMIDI=ON`, `-DUSE_LIBMPEG2=ON`,
  `-DUSE_MPG123=ON`, `-DUSE_UAENET_PCAP=ON`, `-DUSE_UAENET_TAP=ON` and `-DUSE_ZSTD=ON`: the
  features that each need a library. They are:
  serial port emulation through [libserialport](#port-libserialport);
  networking through [enet](#port-enet) and through [libpcap](#port-libpcap) or a TAP device;
  MIDI through [portmidi](#port-portmidi);
  CD32 full-motion video through [libmpeg2](#port-libmpeg2);
  MP3 CD tracks through [mpg123](#port-mpg123);
  and CHD compressed disk images through [zstd](#port-zstd).
  All are upstream's defaults, named. Configure, the step that inspects the system before
  compiling, stops when libpcap or mpg123 is missing. A missing libserialport, enet, portmidi or
  zstd costs only a `STATUS` message and the feature. Every one of these libraries is in
  `depends`, so none is missing.
- `-DUSE_GPIOD=OFF` — No GPIO-driven LEDs, a feature for single-board computers. Upstream's
  default, named.
- `-DUSE_FFMPEG=OFF` — With `-DUSE_WEBP=OFF`: no FFmpeg or libwebp media decoding. Only the
  emulated ZZ9000 graphics card uses it, to play audio, video and WebP images for Amiga software
  written for that card. Both options are on by default and take effect whenever configure finds
  the libraries, which are not in `depends`.
- `-DUSE_IPC_SOCKET=ON` — The remote-control interface on a Unix socket, a channel between
  programs on one machine. Upstream's default, named.
- `-DWITH_LTO=OFF` — With `-DWITH_OPTIMIZE=OFF`: no link-time optimisation and none of upstream's
  native-CPU tuning. That tuning would tie the binary to the processor that built it. Upstream's
  defaults, named.
- `-DBUNDLE_SDL=OFF` — Links the system [sdl3](#port-sdl3) and does not copy SDL's shared
  libraries into the package. Upstream offers that copy for distributions without SDL 3.
  Upstream's default, named.

## Patches

- `no-update-check.patch` — Makes `get_update_method()` return `DISABLED` on Linux, so Amiberry does not look for a newer version of itself. Upstream returns `NOTIFY_ONLY` unless `FLATPAK_ID` is set, and at start-up queries GitHub's release API for a newer Amiberry when the update check is enabled. The WHDLoad-database download the user starts is untouched.
- `system-tinyxml2.patch` — Drops `src/tinyxml2.cpp` from the source list and links the `tinyxml2::tinyxml2` target of the [tinyxml2](#port-tinyxml2) port instead. `build.sh` also deletes the bundled `tinyxml2.cpp` and `tinyxml2.h`, so the program cannot compile against its own copy by accident.

## Notes

The native file dialogs come from a separate project, nativefiledialog-extended. Upstream includes
it as a git submodule, a pointer to another repository, and the release archive leaves that
directory empty. Without it the build falls back to its own ImGui file dialog. The recipe fetches
a commit of it as a second source, `_nfd` in `kpkgbuild`, and `build.sh` moves it into
`external/nativefiledialog-extended`.

Amiberry builds it with `NFD_PORTAL` forced on. It then opens the file chooser of
[xdg-desktop-portal](#port-xdg-desktop-portal) over D-Bus, the message bus desktop programs talk
on, and links no GTK. Its Wayland code is generated from the xdg-foreign protocol in another
submodule, `3ps/wayland-protocols`, which is empty in the commit archive too. `build.sh` replaces
that directory with a symbolic link to `/usr/share/wayland-protocols`, which is why
[wayland-protocols](#port-wayland-protocols) is in `depends`.

The AROS Kickstart ROMs and the WHDLoad boot binaries the package installs are 68k code for the
emulated machine. They are one of the payloads the tree does not compile (see
[What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source)).

Upstream's desktop entry, the file that puts a program in the menu and lists the file types it
opens, is replaced by one without `application/x-cue`. A cue sheet is any CD image, and its
default player should not be an Amiga emulator.
