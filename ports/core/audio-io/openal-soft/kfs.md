## About

OpenAL is an interface for 3D positional audio, and OpenAL Soft implements it. Games and emulators
play through it. It tries PipeWire first, then PulseAudio, ALSA and JACK, and renders binaural sound
for headphones from data built into the library.

## Flags

- `-DALSOFT_UPDATE_BUILD_VERSION=OFF` — do not ask git for the version; the source is a tarball.
- `-DALSOFT_ENABLE_MODULES=OFF` — compile from headers, not as C++20 modules.
- `-DALSOFT_NO_CONFIG_UTIL=ON` — leave out the Qt settings program; the settings are text in
  `~/.config/alsoft.conf`.
- `-DALSOFT_REQUIRE_RTKIT=ON`, `-DALSOFT_REQUIRE_PIPEWIRE=ON`, `-DALSOFT_REQUIRE_PULSEAUDIO=ON`,
  `-DALSOFT_REQUIRE_ALSA=ON`, `-DALSOFT_REQUIRE_JACK=ON` — stop when the library is missing; without
  this the backend is dropped silently.
- `-DALSOFT_BACKEND_OSS=OFF`, and the sndio, PortAudio and SDL ones — they reach the same server by
  a longer way, or none at all.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_MySOFA=ON` — `makemhr` and `sofa-info` are otherwise left out
  without [libmysofa](#port-libmysofa).

## Notes

- Keep `-DCMAKE_CXX_SCAN_FOR_MODULES=OFF`. CMake 4.5 otherwise builds the standard library's module
  with openal-soft's `-Werror=undef`, which stops in GCC's `std.compat.cc`.
- Upstream installs only `openal-info` and `makemhr`. `build.sh` copies the other three tools.
