## About

SDL3_mixer plays sound effects and music for SDL 3 programs. It mixes any number of tracks into one
[sdl3](#port-sdl3) audio stream. It reads WAV, AIFF, AU, VOC, FLAC, Ogg Vorbis, Opus, MP3 and
WavPack files, tracker modules, MIDI scores and the console chiptune formats.

As in [sdl2-mixer](#port-sdl2-mixer), its SDL 2 counterpart, every compressed format is decoded by
the library port that owns it, and that library is linked rather than loaded at run time. Upstream
compiles in single-file copies of three decoders (dr_flac, dr_mp3, stb_vorbis); this build leaves
them out.

## Flags

- `-DSDLMIXER_VENDORED=OFF` — Builds against the codec libraries in the root, the system being
  built, rather than upstream's own copies. Those copies are git submodules that
  `external/download.sh` fetches, and the release tarball does not contain them. This is upstream's
  default everywhere but MSVC and Android, named here.
- `-DSDLMIXER_STRICT=ON` — Stops configure when a library a named format needs is missing.
  Upstream's default is off, and a missing library then builds the library without that format.
- `-DSDLMIXER_DEPS_SHARED=OFF` — Links each codec library, the library that decodes one format.
  Upstream's default loads each one with `dlopen` at run time instead. A dlopened library is a
  dependency the package solver cannot see, and a missing one is a format that silently stops
  playing.
- `-DSDLMIXER_TESTS=OFF`, `-DSDLMIXER_EXAMPLES=OFF` — Builds neither the unit tests nor the example
  programs, which upstream builds by default when SDL3_mixer is the top-level project.
- `-DSDLMIXER_INSTALL_MAN=ON` — Generates and installs a manual page for every public function.
  Upstream's default is off. The pages are written from the headers by
  `build-scripts/wikiheaders.pl`, which is why [perl](#port-perl) is in `depends`.
- `-DSDLMIXER_FLAC_LIBFLAC=ON`, `-DSDLMIXER_FLAC_DRFLAC=OFF` — Plays FLAC through
  [flac](#port-flac)'s libFLAC alone. Upstream also builds the dr_flac copy by default.
- `-DSDLMIXER_MP3_MPG123=ON`, `-DSDLMIXER_MP3_DRMP3=OFF` — Plays MP3 through
  [mpg123](#port-mpg123) alone. Upstream also builds the dr_mp3 copy by default.
- `-DSDLMIXER_VORBIS_VORBISFILE=ON`, `-DSDLMIXER_VORBIS_STB=OFF`, `-DSDLMIXER_VORBIS_TREMOR=OFF` —
  Plays Ogg Vorbis through [libvorbis](#port-libvorbis)'s vorbisfile alone. That leaves out the
  stb_vorbis copy upstream builds by default, and Tremor, the integer-only decoder, which is not a
  port.
- `-DSDLMIXER_MOD_XMP=ON`, `-DSDLMIXER_MOD_XMP_LITE=OFF` — Plays tracker modules through the full
  [libxmp](#port-libxmp), not libxmp-lite, which plays fewer formats.
- `-DSDLMIXER_MIDI_FLUIDSYNTH=ON` — Plays MIDI through [fluidsynth](#port-fluidsynth), tried before
  the built-in Timidity. FluidSynth plays from a SoundFont, a file of instrument sounds. With
  no SoundFont given by the program, it opens the first of three distribution paths that exists;
  `/usr/share/soundfonts/default.sf2`, which [fluidr3-gm-sf3](#port-fluidr3-gm-sf3) installs, is
  one of them. With none of the three present, FluidSynth still accepts the score and plays it
  silent; it does not pass it on to Timidity.
- `-DSDLMIXER_MIDI_TIMIDITY=ON` — Builds SDL3_mixer's own copy of Timidity, which plays a score
  only when FluidSynth refuses it. It needs a `timidity.cfg` and a patch set, the files of
  instrument sounds it plays from. They are named by `TIMIDITY_CFG` or found at one of three paths
  under `/etc` or as `timidity.cfg` in the working directory, and no port installs one.
- `-DSDLMIXER_FLAC=ON`, `-DSDLMIXER_GME=ON`, `-DSDLMIXER_MOD=ON`, `-DSDLMIXER_MP3=ON`,
  `-DSDLMIXER_MIDI=ON`, `-DSDLMIXER_OPUS=ON`, `-DSDLMIXER_WAVPACK=ON` — Upstream's defaults, named
  in the recipe. The chiptune formats go through [libgme](#port-libgme), Opus through
  [opusfile](#port-opusfile), WavPack through [wavpack](#port-wavpack).
