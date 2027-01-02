## About

FluidSynth plays MIDI with a SoundFont. SDL_mixer and the Doom engines use it. Its default SoundFont
is [fluidr3-gm-sf3](#port-fluidr3-gm-sf3)'s.

## Flags

- `-Denable-jack=ON` — PipeWire's JACK library.
- `-Denable-ladspa=ON` — LADSPA effects.
- `-Denable-signalsmith=OFF` — its source is missing from the release archive.

## Notes

- Without `-Denable-libsndfile=ON` it refuses that SoundFont.
- `ON` means "if available", and a missing library is dropped silently. `build.sh` checks JACK and
  LADSPA; name every new switch.
- CMake would download gcem. `build.sh` unpacks it into `gcem/` first. On a bump, take the revision
  upstream names.
