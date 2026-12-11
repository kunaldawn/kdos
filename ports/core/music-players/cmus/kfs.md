## About
[cmus]{.idx} is a music player for the terminal. It has a library view, playlists and a play
queue, and you drive it entirely from the keyboard. It decodes through one input plugin per format
and plays through one output plugin. Which plugins exist is chosen when cmus is configured.

## Flags
cmus's `configure` takes `CONFIG_<NAME>=y` or `=n` for every plugin. Most of them default to
`auto`, which builds the plugin whenever its library happens to be found. With `y`, a library that
is not found stops the configure. The recipe names every plugin, so a missing codec port stops the
build instead of leaving that format out.

- `CONFIG_ALSA=y` — build the ALSA output, the one output plugin. Sound on KDOS reaches PipeWire
  through ALSA's default device, so the ALSA plugin is the whole route.
- `CONFIG_FLAC=y` — with `CONFIG_VORBIS`, `CONFIG_OPUS`, `CONFIG_MAD`, `CONFIG_WAV`, `CONFIG_CUE`,
  `CONFIG_AAC`, `CONFIG_WAVPACK` and `CONFIG_MIKMOD`: build the dedicated input plugins. They use
  [flac](#port-flac), [libvorbis](#port-libvorbis), [opusfile](#port-opusfile),
  [libmad](#port-libmad) for MP3, [faad2](#port-faad2) for raw ADTS AAC, [wavpack](#port-wavpack)
  and [libmikmod](#port-libmikmod) for tracker modules, plus WAV files and cue sheets.
- `CONFIG_FFMPEG=y` — build the catch-all input through [ffmpeg](#port-ffmpeg). It plays what no
  dedicated plugin does, such as `.m4a` (AAC or ALAC in an MP4 container), `.wma`, `.ape` and
  `.shn`. cmus ranks its dedicated plugins above it, so MP3 still goes through libmad.
- `CONFIG_MPRIS=y` — publish the player on the session bus over MPRIS, the D-Bus interface that
  media keys and the panel use to control a player. cmus does this through [basu](#port-basu).
  configure prefers libelogind to basu, and the tree has both; `mpris-basu.patch` makes it take
  basu, the one sd-bus library on KDOS.
- `CONFIG_CDIO=y` — play audio CDs. They are read through `libcdio_cdda` from
  [libcdio-paranoia](#port-libcdio-paranoia), on [libcdio](#port-libcdio).
- `CONFIG_PULSE=n` — build no PulseAudio output. cmus ranks it above ALSA, so building it would
  send every cmus stream to PipeWire's PulseAudio service instead, a second route to the same
  server.
- `CONFIG_JACK=n` — with `CONFIG_AO`, `CONFIG_ARTS`, `CONFIG_ROAR`, `CONFIG_SNDIO`, `CONFIG_SUN`,
  `CONFIG_OSS`, `CONFIG_COREAUDIO`, `CONFIG_AAUDIO` and `CONFIG_WAVEOUT` set to `n`: leave out the
  other output plugins. `CONFIG_SAMPLERATE=n` leaves out the libsamplerate resampling that only
  the JACK output uses.
- `CONFIG_MP4=n` — build no second `.m4a` reader. It needs mp4v2, which is not a port, and ffmpeg
  reads the container.
- `CONFIG_MPC=n` — with `CONFIG_MODPLUG`, `CONFIG_BASS`, `CONFIG_VTX` and `CONFIG_TREMOR` set to
  `n`: leave out the remaining input plugins, for Musepack, libmodplug's modules, BASS, VTX
  chiptunes and the integer Vorbis decoder.
- `CONFIG_CDDB=n` — build no CDDB lookup of a disc's track names. It needs libcddb, which is not a
  port, so an audio CD lists as numbered tracks. `CONFIG_DISCID=n` leaves out the disc
  identification through [libdiscid](#port-libdiscid) as well.

## Notes
A desktop entry is the `.desktop` file that describes a program to the application menu. Upstream
ships none, so the entry is KDOS's own. It sets `Terminal=true`, which starts cmus inside a
terminal window.
