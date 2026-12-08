## About

[SoX]{.idx}, Sound eXchange, is a command-line audio tool. It converts audio between formats
and runs it through a chain of effects, such as resampling, filtering, mixing, trimming and
spectrograms. Its commands are `sox`, `play`, `rec` and `soxi`. Its library, `libsox`, is the
same code for other programs to use.

In KDOS, [k3b](#port-k3b) and [mlt](#port-mlt) link the library, and [kajongg](#port-kajongg)
runs the `sox` command to place each player's voice in the stereo field.

## Flags

- `-Wno-implicit-function-declaration`, with `-Wno-implicit-int`, `-Wno-int-conversion`,
  `-Wno-incompatible-pointer-types` and `-Wno-return-mismatch` added to `CFLAGS` — Silence the
  diagnostics GCC 14 and later report as errors. The 14.4.2 sources are older than that change
  in the compiler, and the flags let them compile as released. See
  [Newer-compiler diagnostics as errors](../../../../docs/kdos/05-developer/build-troubleshooting.md#newer-compiler-diagnostics-as-errors).
- `--with-distro=KDOS` — Set the distribution name kept in libsox's version information. `sox`
  prints it on an `issue:` line of its version report at verbosity 4 or more, as in
  `sox -V4 --version`.
- `--with-libltdl` — Load external code through libtool's `libltdl`, a library for opening
  plug-ins at run time. That is why `libtool` is a dependency. The LADSPA effect needs it. It is
  also the one switch here that cannot fail loudly: when `configure` does not find `ltdl.h` and
  `libltdl`, it turns libltdl off without an error, and the LADSPA effect goes with it.
- `--with-ladspa` — Build the `ladspa` effect, which runs LADSPA plug-ins (audio effects built
  as loadable libraries) inside a sox effects chain. sox carries its own copy of `ladspa.h` and
  opens plug-ins at run time, so the `ladspa` port is not a build dependency. The plug-ins that
  port installs are what the effect finds.
- `--with-magic`, `--with-png`, `--with-mad`, `--with-id3tag`, `--with-lame`, `--with-twolame=yes`
  — Each enables one library: `libmagic` (from `file`) to recognise a file's type by its
  contents, `libpng` for the `spectrogram` effect, `libmad` to decode MP3, `libid3tag` to read MP3
  tags, LAME to encode MP3 and TwoLAME to encode MP2. Naming a switch, with or without `=yes`,
  makes a missing library a configure error rather than a feature dropped without a word.
- `--with-mp3=yes`, `--with-oggvorbis=yes`, `--with-opus=yes`,
  `--with-flac=yes`, `--with-wavpack=yes`, `--with-gsm=yes`, `--with-sndfile=yes` — The formats
  sox's `AC_OPTIONAL_FORMAT` macro handles. `yes` links each into `libsox` (where `dyn` would load
  it at run time) and makes a missing library a configure error. GSM is always available,
  because sox carries its own copy. The `gsm` port, found by its `gsm/gsm.h`, makes sox use the
  system `libgsm` instead.
- `--with-alsa=yes` — Build the `alsa` audio device, through which `play` and `rec` reach sound.
  ALSA is the kernel's sound interface and the library programs use to reach it. On KDOS the
  default ALSA device is PipeWire; see
  [Reaching the graph from a plain ALSA program on the host](../../../../docs/kdos/03-architecture/session.md#reaching-the-graph-from-a-plain-alsa-program-on-the-host).
- `--without-amrwb`, `--without-amrnb` — Leave out the AMR wide-band and narrow-band speech
  formats. They need opencore-amr, and the tree has no port of it.
- `--without-ao`, `--without-pulseaudio` — Leave out the libao and PulseAudio output devices.
  Both libraries are ports, but PipeWire's ALSA device is where every program on the system
  reaches the card, so a PulseAudio device would be a second path to the same place.
- `--without-sndio`, `--without-oss`, `--without-sunaudio`, `--without-coreaudio`,
  `--without-waveaudio` — Leave out the audio interfaces of OpenBSD, the Open Sound System,
  Solaris, macOS and Windows.

## Patches

- `musl-rewind-pipe.patch` — Replaces the `#error FIX NEEDED HERE` in `src/formats.c` with the `NO_REWIND_PIPE` fallback. sox rewinds a pipe after sniffing its header by reaching into the C library's `FILE` buffer, and the source knows only glibc's and a few other layouts; musl's `FILE` is opaque.

## Notes

- **A pipe needs its type spelled out.** With `NO_REWIND_PIPE`, sox does not detect the format of
  standard input when another command pipes audio into it. `cat x.wav | sox --info -` fails, and
  `cat x.wav | sox -t wav - …` works, because `-t wav` names the format.
