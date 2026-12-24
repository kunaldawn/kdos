## About

PortAudio is a portable C library, with a C++ binding, that programs use to record and play sound
in real time. A program such as Audacity calls PortAudio, and PortAudio reaches the sound card
through one of its host APIs, its name for the sound systems it can talk to.

This build has two host APIs, ALSA (the Linux kernel's sound interface) and JACK (a sound server
interface that audio production programs use). PipeWire, the sound server on KDOS, serves both.
ALSA goes through PipeWire's ALSA plugin, and JACK goes through the `libjack` that
[pipewire](#port-pipewire) installs. That is why the port is listed in `42_graphics` after
`pipewire` and not in `41_system`.

Audacity, Tenacity, LMMS, GNU Radio, Octave and fldigi are among the ports that link it.

## Flags

- `--with-alsa` — Builds the ALSA host API, against [alsa-lib](#port-alsa-lib).
- `--with-jack` — Builds the JACK host API, against PipeWire's JACK library. configure, the script
  that prepares the build, looks for a `jack` pkg-config module, the small file a library installs
  so that builds can find it. When it finds none it leaves the host API out with no error, so
  `build.sh` checks that the generated `Makefile` compiles `src/hostapi/jack/pa_jack.o` and stops
  otherwise.
- `--without-oss`, `--without-asihpi` — Leave out the OSS host API and the one for AudioScience
  HPI sound cards. Both are detected by default; naming them keeps them out.
- `--enable-cxx` — Builds the C++ binding, `libportaudiocpp`.
- `-j1` — Makes `make` build and install serially, one job at a time. In the top `Makefile`, the
  `all` target names the library and the recursive build of `bindings/cpp` as independent
  prerequisites, so under a parallel make the C++ binding can link against `lib/libportaudio.la`
  before the library is written.
