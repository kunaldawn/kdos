## About

[libsndfile]{.idx} reads and writes sound files through one API: the PCM formats itself, and FLAC,
Ogg Vorbis, Opus and MP3 through the codec libraries. [pipewire](#port-pipewire),
[libpulse](#port-libpulse), [sox](#port-sox), [speech-dispatcher](#port-speech-dispatcher),
[openal-soft](#port-openal-soft) and [fluidsynth](#port-fluidsynth) use it. It installs the
`sndfile-*` commands.

## Flags

- `-DCMAKE_REQUIRE_FIND_PACKAGE_Ogg=ON` — With its like for the other codecs and ALSA, stops the
  build when that library is missing.

## Notes

- Without the `CMAKE_REQUIRE_FIND_PACKAGE_*` switches, a missing library gives a narrower libsndfile
  and no message. MP3 needs both [mpg123](#port-mpg123) and [lame](#port-lame): one missing turns it
  off for reading and writing. Without ALSA, `sndfile-play` writes to `/dev/dsp`.
- The patches are upstream commits made after 1.2.2, and fix every CVE listed against it. Delete the
  series when a later release carries them.
