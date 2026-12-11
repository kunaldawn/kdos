## About
[mpg123]{.idx} decodes MPEG audio, MP3 above all: it turns the compressed file back into sound.
The port installs three libraries and four programs:

- `libmpg123` is the decoder.
- `libout123` plays audio through an output module.
- `libsyn123` generates and converts sample formats.
- On top of them are the `mpg123` player, the `out123` command and the `mpg123-id3dump` and
  `mpg123-strip` tools.

[lame](#port-lame) decodes through it, and [libsndfile](#port-libsndfile),
[gst-plugins-good](#port-gst-plugins-good), [sdl2-mixer](#port-sdl2-mixer), [mpd](#port-mpd) and
[vlc](#port-vlc) read MP3 with it.

## Flags
- `--enable-components` — Build the three libraries and the programs, `mpg123`, `out123`,
  `mpg123-id3dump` and `mpg123-strip`, with their default components. It is configure's default,
  written out in the recipe.
- `--enable-modules` — Build the audio outputs as modules, separate files that `libout123` loads
  at run time. It is the default for a shared-library build, written out in the recipe.
- `--with-audio=alsa` — Build only the ALSA output module, against [alsa-lib](#port-alsa-lib),
  the one audio library in `depends`. The PulseAudio and PortAudio outputs would need
  [libpulse](#port-libpulse) or [portaudio](#port-portaudio), and each of those depends on
  [libsndfile](#port-libsndfile), directly or through [pipewire](#port-pipewire), which depends on
  this port. ALSA's default device reaches the session's PipeWire (see
  [Reaching the graph from a plain ALSA program on the host](../../../../docs/kdos/03-architecture/session.md#reaching-the-graph-from-a-plain-alsa-program-on-the-host)).
- `--with-default-audio=alsa` — Set the modules to try at run time: ALSA alone, so no module the
  package does not carry is probed. The package carries `output_alsa.so` and the silent
  `output_dummy.so`.
- `--with-network=exec` — Choose how mpg123 fetches a network stream. Streams over HTTPS go
  through an `exec` of `curl` or `wget`, which means mpg123 runs one of those programs. Plain
  HTTP, as Shoutcast uses, goes through mpg123's internal code, which is always built.
- `--enable-ipv6` — IPv6 support in that internal network code.
