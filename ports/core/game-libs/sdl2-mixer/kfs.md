## About

SDL2_mixer plays sound effects and music for SDL 2 programs. Each format is decoded by its own port,
not by a copy in the source.

## Flags

- `-DSDL2MIXER_DEPS_SHARED=OFF` — Links each codec library, so the package solver sees it.
- `-DSDL2MIXER_CMD=OFF` — Runs no outside player for a program that calls `Mix_SetMusicCMD`.
- `-DSDL2MIXER_GME=ON` — Plays console chiptunes.
- `-DSDL2MIXER_MOD_MODPLUG=OFF` — It claims the same formats as libxmp, which plays more.

## Notes

FluidSynth's only default SoundFont is `/usr/share/sounds/sf2/FluidR3_GM.sf2`, from
[fluidr3-gm-sf3](#port-fluidr3-gm-sf3). Without it a MIDI file does not load.
