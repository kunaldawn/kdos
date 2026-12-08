## About

FluidSynth is a software synthesiser. It plays MIDI, a format that records which notes to play
rather than the sound itself, and it makes the sound with the recorded instruments of a SoundFont
file. The port installs the `fluidsynth` program and the library `libfluidsynth`, which SDL_mixer,
the Doom engines and other programs use for their MIDI music.

The SoundFont comes from [fluidr3-gm-sf3](#port-fluidr3-gm-sf3). That port installs
`/usr/share/soundfonts/default.sf2`, a link to its SF3 SoundFont. This is the path FluidSynth
compiles in as its default (`DEFAULT_SOUNDFONT` in `cmake_admin/DefaultDirs.cmake`), so
`fluidsynth -a alsa tune.mid` plays with no SoundFont named.

## Flags

- `-Denable-alsa=ON`, `-Denable-pipewire=ON` — Build the audio drivers for ALSA, the kernel's sound
  interface, and for PipeWire, the sound server of the desktop. The desktop session runs PipeWire
  while a text console has only ALSA, so both are built.
- `-Denable-pulseaudio=OFF` — Builds no PulseAudio driver. In the session, the PipeWire driver
  reaches the same graph directly.
- `-Denable-jack=ON` — Build the audio and MIDI drivers for JACK, a programming interface for
  connecting audio programs, against PipeWire's `libjack`. There is no JACK server. Once `jack.pc`
  is installed, a port that leaves JACK on auto-detection gains it or not by build order. The flag
  is therefore named, with [pipewire](#port-pipewire) in `depends` (see
  [JACK programs on the host](../../../../docs/kdos/03-architecture/session.md#jack-programs-on-the-host)).
- `-Denable-sdl3=OFF`, `-Denable-oss=OFF` — Builds neither the SDL 3 audio driver nor the OSS one.
- `-Denable-readline=ON` — Line editing in the `fluidsynth` shell, through readline.
- `-Denable-libsndfile=ON` — Use [libsndfile](#port-libsndfile) for two things: rendering to an
  audio file, and decoding the Ogg Vorbis samples of an SF3 SoundFont. Without it FluidSynth
  refuses a version 3 SoundFont, which is what fluidr3-gm-sf3 installs.
- `-Denable-dbus=ON` — Use D-Bus, the message bus programs talk to each other over. Through it
  FluidSynth asks rtkit for a realtime audio thread.
- `-Denable-openmp=ON` — Use OpenMP, from GCC's libgomp, which spreads work over several
  processor cores. A SoundFont's samples are decoded in parallel as it loads, the effects units
  run in parallel, and the voice-mixing loops are vectorised.
- `-Denable-ladspa=ON` — LADSPA effect units in the audio path, against [ladspa](#port-ladspa).
- `-Denable-signalsmith=OFF` — Builds without the Signalsmith reverb and limiter. Their source is a
  git submodule, a separate repository linked into the source tree, `signalsmith-audio-basics/`,
  which the release archive leaves empty.
- `-Denable-systemd=OFF` — Builds without libsystemd. The `fluidsynth` program would link it only
  to report readiness to a systemd service manager with `sd_notify()`, and KDOS has no systemd
  (see [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager)).
- `-Denable-midishare=OFF` — Builds no MidiShare driver, because MidiShare is not a port.

## Notes

Upstream's `enable-*` switches mean "if it is available": a feature whose library is not found is
left out without an error. Each probe is therefore named on, with its port in `depends`, or named
off. The two `grep -q` lines after configure check `config.h` for JACK and LADSPA. If one of those
probes came back empty, the build stops instead of shipping without them.

FluidSynth requires gcem, a header-only compile-time maths library. Upstream keeps it as a git
submodule too, and the release archive leaves its `gcem/` directory empty.
`cmake_admin/FindGCEM.cmake` looks for `gcem/include/gcem.hpp` in the source tree, and only when
that file is missing does it download the archive from GitHub at configure time. The build has no
network, so the pinned revision is the recipe's second `source =`, and `build.sh` unpacks it into
`gcem/` where the probe looks. Nothing is compiled or installed from it.
