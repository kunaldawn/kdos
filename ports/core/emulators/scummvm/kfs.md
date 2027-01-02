## About
ScummVM plays classic adventure and role-playing games from their original data files, which you
supply. It uses SDL 2 through [sdl2-compat](#port-sdl2-compat).

## Flags
- `--enable-release` — Build for release. It also turns the update check on, so `--disable-updates`
  must come after it.
- `--disable-Werror` — Do not stop on a compiler warning.
- `--disable-cloud`, `--disable-libcurl`, `--disable-sdlnet`, `--disable-enet`, `--disable-dlc`,
  `--disable-scummvmdlc`, `--disable-discord` — Leave out everything that uses the network.
- `--disable-gtk` — Use ScummVM's own file browser.
- `--disable-eventrecorder` — Leave out a developer's tool.
- `--enable-tts` — Read menus and subtitles aloud through
  [speech-dispatcher](#port-speech-dispatcher).
- `--disable-translation` — Build the English interface only.
- `--enable-alsa` — This and the other libraries are named, so that a missing one stops the build.
- `--disable-fluidlite`, `--disable-sonivox`, `--disable-mpcdec`, `--disable-tremor`,
  `--disable-retrowave`, `--disable-opl2lpt` — None is a port.
- `--disable-seq-midi`, `--disable-timidity`, `--disable-sndio` — FluidSynth and the MT-32 emulator
  play MIDI.

## Notes
configure takes SDL's flags only from `sdl2-config`, and the tree has none. `build.sh` writes a
stand-in that asks `pkg-config`, first on `PATH`, and never installs it.
