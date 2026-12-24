## About

ScummVM runs classic point-and-click adventure and role-playing games from their original data
files. It does this by reimplementing each game's engine: LucasArts' SCUMM games, Sierra's,
Revolution's and many others. The player supplies the game data.

It is an SDL 2 program. SDL is a library that gives a program its window, input and sound; here
[sdl2-compat](#port-sdl2-compat) provides the SDL 2 interface on top of SDL 3. ScummVM has its own
launcher and menus and uses no toolkit (a library of ready-made buttons and menus).

## Flags

- `--enable-release` — Selects release mode, which defines `RELEASE_BUILD` and turns on
  optimisations. `--disable-debug` and `--enable-optimizations` say the same thing directly, and
  the build carries no debugging symbols. Release mode also turns the update checker on, so
  `--disable-updates` has to come after it on the command line: configure, the script that
  prepares the build, reads the switches in order.
- `--disable-Werror` — Stops configure promoting some compiler warnings to errors, which it does
  by default.
- `--disable-cloud` — This switch, `--disable-libcurl`, `--disable-sdlnet`, `--disable-enet`,
  `--disable-dlc`, `--disable-scummvmdlc`, `--disable-updates`, `--disable-sparkle`,
  `--disable-discord` and `--disable-libunity` leave out everything that reaches the network or
  another desktop's services. That covers cloud saves, the libcurl and SDL_net networking
  libraries, ENet multiplayer, the DLC and update downloaders, Discord presence and the Unity
  launcher.
- `--disable-gtk` — Builds no GTK file dialogs. ScummVM uses the launcher's own file browser.
- `--disable-eventrecorder` — Leaves out the event recorder, a developer tool for replaying
  input.
- `--enable-tts` — Builds text to speech through [speech-dispatcher](#port-speech-dispatcher),
  which reads the menus and subtitles aloud.
- `--disable-translation` — Builds no translated interface messages.
- `--enable-alsa` — This switch and the other `--enable-` switches that follow it name libraries
  that configure would otherwise probe for: FluidSynth, the MT-32 emulator, Ogg, Vorbis, FLAC,
  MAD, FAAD, Theora, VPx, JPEG, PNG, GIF, FreeType, FriBidi, zlib, MPEG-2, A/52 and OpenMPT. With
  a library named on, configure skips the probe, and a missing library fails the build instead of
  quietly producing a smaller program. MPEG-2 and A/52 play the cutscenes of some games, and
  OpenMPT plays the tracker-module music.
- `--disable-fluidlite` — This switch and `--disable-sonivox`, `--disable-mpcdec`,
  `--disable-tremor`, `--disable-retrowave` and `--disable-opl2lpt` turn off libraries and
  hardware drivers that have no port here, so that configure does not try to detect them. They
  are FluidLite and Sonivox MIDI, Musepack audio, the Tremor integer Vorbis decoder (full Vorbis
  is used), and the RetroWave and OPL2LPT sound-card adapters.
- `--disable-seq-midi` — Builds no OSS MIDI sequencer. With `--disable-timidity` and
  `--disable-sndio`, it also builds no MIDI through TiMidity's network socket or sndio. MIDI is
  played by FluidSynth or the built-in MT-32 emulator.
- `--disable-mikmod` — Leaves out MikMod. configure uses it only when OpenMPT is absent.
- `--disable-readline` — Builds the text debug console without readline.

## Notes

The SDL 2 interface comes from sdl2-compat, whose `Provides: sdl2` answers pkg-config, the tool a
build asks for a library's compile and link flags. Once pkg-config answers for `sdl2`, configure
takes its SDL flags only from an `sdl2-config` script found on `PATH`, and there is none here.
Without one it reads pkg-config's own version as SDL's and fails its probe.

`build.sh` therefore writes a small `sdl2-config` into `$SRC_ROOT/sdl-shim` and puts that
directory first on `PATH`. The script answers `--cflags`, `--libs` and `--version` from
pkg-config.

The menu icon is upstream's SVG, which its install puts in `hicolor/scalable` as
`org.scummvm.scummvm.svg`. Upstream's menu entry is replaced, and SDL names the Wayland window
after the executable, `scummvm`.
