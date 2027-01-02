## About

SDL3_mixer plays sound effects and music for SDL 3 programs. As in [sdl2-mixer](#port-sdl2-mixer),
each format is decoded by its own port, and not by a copy in the source.

## Flags

- `-DSDLMIXER_STRICT=ON` — Stops when the library of a named format is missing, and does not drop
  the format in silence.
- `-DSDLMIXER_DEPS_SHARED=OFF` — Links each codec library, so the package solver sees it. Upstream
  opens them at run time.
- `-DSDLMIXER_TESTS=OFF`, `-DSDLMIXER_EXAMPLES=OFF` — Builds neither.
- `-DSDLMIXER_INSTALL_MAN=ON` — Installs the manual pages, which need [perl](#port-perl).
- `-DSDLMIXER_FLAC_DRFLAC=OFF`, `-DSDLMIXER_MP3_DRMP3=OFF`, `-DSDLMIXER_VORBIS_STB=OFF` — Leaves out
  the bundled decoders, which upstream builds too.
- `-DSDLMIXER_MOD_XMP_LITE=OFF` — Uses the full [libxmp](#port-libxmp), which plays more formats.

## Notes

A MIDI file plays through [fluidsynth](#port-fluidsynth) with `/usr/share/soundfonts/default.sf2`,
from [fluidr3-gm-sf3](#port-fluidr3-gm-sf3). Without a SoundFont it plays silent: FluidSynth accepts
the file and does not pass it to Timidity.
