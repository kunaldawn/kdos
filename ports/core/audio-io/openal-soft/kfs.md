## About

OpenAL is a programming interface for 3D positional audio: a program places sounds around a
listener and the library works out what each ear hears. Games and emulators use it. OpenAL Soft
is an implementation of that interface.

In KDOS it plays through PipeWire first, with PulseAudio, ALSA and JACK behind it. All four reach
the same PipeWire server. It also renders binaural sound for headphones from HRTF data that is
built into the library. An HRTF, a head-related transfer function, describes how a sound from a
given direction reaches each ear.

## Flags

- `-DALSOFT_UPDATE_BUILD_VERSION=OFF` — Stops the build asking git for the commit and branch to
  compile in. A release tarball is not a git checkout.
- `-DALSOFT_ENABLE_MODULES=OFF` — Compiles from headers rather than as C++20 modules, which
  upstream uses by default where the compiler supports them.
- `-DCMAKE_CXX_SCAN_FOR_MODULES=OFF` — Stops CMake scanning the source for C++ modules. CMake
  4.5 offers `import std` to every C++20 target it scans and, under Ninja, builds the standard
  library's module with the target's own warnings. openal-soft's `-Werror=undef` stops that build
  in GCC's `std.compat.cc`. No source here imports a module once `ALSOFT_ENABLE_MODULES` is off.
- `-DALSOFT_UTILS=ON` — Builds the utilities: `openal-info`, `makemhr`, `uhjdecoder`,
  `uhjencoder` and `sofa-info`. Upstream's install rule installs only the first two, so
  `build.sh` copies the other three into `/usr/bin` after the install.
- `-DALSOFT_NO_CONFIG_UTIL=ON` — Leaves out `alsoft-config`, a Qt program. Its settings are plain
  text, read from `~/.alsoftrc` and `~/.config/alsoft.conf`.
- `-DALSOFT_EXAMPLES=OFF`, `-DALSOFT_TESTS=OFF`, `-DALSOFT_INSTALL_EXAMPLES=OFF` — Builds no
  example players and no tests.
- `-DALSOFT_EMBED_HRTF_DATA=ON` — Compiles the default HRTF data sets into the library, so
  binaural output needs no data files. It is upstream's default.
- `-DALSOFT_RTKIT=ON`, `-DALSOFT_REQUIRE_RTKIT=ON` — Builds the RTKit fallback, and fails the
  configure step if its D-Bus support is missing. The mixer thread first raises itself to
  real-time priority with `pthread_setschedparam`, so that the kernel runs it ahead of ordinary
  work. It asks RTKit over D-Bus only when that fails. The image ships no RTKit daemon. The
  direct call succeeds for a member of `audio`, which every human account is, because
  `pam_limits` gives that group `RLIMIT_RTPRIO` 95 at login (see
  [Starting a session](../../../../docs/kdos/03-architecture/session.md#starting-a-session)).
- `-DALSOFT_BACKEND_PIPEWIRE=ON` — Turns on the PipeWire output backend. This entry also covers
  the other three backends turned on with it, PulseAudio, ALSA and JACK, each with its
  `ALSOFT_REQUIRE_` switch also on (`-DALSOFT_REQUIRE_PIPEWIRE=ON` and the rest). Without the
  `REQUIRE_` switch a backend whose library is missing is dropped at configure time, and the
  library is built with no way to open a device. JACK is PipeWire's `libjack`.
- `-DALSOFT_BACKEND_OSS=OFF`, `-DALSOFT_BACKEND_SNDIO=OFF`, `-DALSOFT_BACKEND_PORTAUDIO=OFF`,
  `-DALSOFT_BACKEND_SDL2=OFF`, `-DALSOFT_BACKEND_SDL3=OFF` — Turns off the other output backends.
  sndio is not a port. PortAudio and SDL would reach the same sound server through another
  library. OSS is the kernel's older device interface, beside PipeWire rather than through it.
- `-DALSOFT_BACKEND_WAVE=ON` — Builds the backend that writes the mix to a WAV file instead of a
  device, chosen in the configuration. It is upstream's default.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_MySOFA=ON` — Makes CMake's `find_package(MySOFA)` a hard
  requirement. `makemhr` and `sofa-info` read SOFA HRTF sets through
  [libmysofa](#port-libmysofa), and upstream otherwise leaves both out when the library is
  missing.
