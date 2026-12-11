## About

[DSDA-Doom]{.idx} is a Doom source port from the PrBoom+ line, aimed at speedrunners. A source
port is a program built from the game's published engine source so that the game runs on a current
system. This one records and plays back demos exactly. It supports the Boom, MBF and MBF21
extensions and UMAPINFO, and it has a software renderer and an OpenGL one.

Doom keeps its game data in WAD files, and a complete game is one file called an IWAD.
[freedoom](#port-freedoom) is in `depends`, so the Freedoom IWADs are in `/usr/share/games/doom`,
where the engine looks for WAD files and where it installs its own `dsda-doom.wad`. They give it a
game to play.

## Flags

- `-DENABLE_PACKAGING=OFF` — do not set up upstream's CPack packaging targets. CPack is CMake's
  tool for making installers and archives of a built program. The targets are on by default when
  the project is built on its own.
- `-DSTRICT_FIND=ON` — make every optional dependency required. Each `find_package` for an
  optional library is given `REQUIRED`, so a missing library fails the configure. Without the flag
  the build would drop a music or image format without a word.
- `-DWITH_FLUIDSYNTH=ON` — with `-DWITH_IMAGE=ON`, `-DWITH_MAD=ON`, `-DWITH_PORTMIDI=ON`,
  `-DWITH_VORBISFILE=ON` and `-DWITH_XMP=ON`: MIDI music through [fluidsynth](#port-fluidsynth),
  PNG and other image formats through [sdl2-image](#port-sdl2-image), MP3 music through
  [libmad](#port-libmad), MIDI out to a device through [portmidi](#port-portmidi), Ogg Vorbis
  music through [libvorbis](#port-libvorbis), and tracker music through
  [libxmp](#port-libxmp). Each is on by default and means "use it if available"; with
  `STRICT_FIND` each is required.

## Notes

The CMake project is in the `prboom2` directory of the source, not at its top, which is why
`build.sh` passes `-S prboom2`.

Upstream installs a desktop entry, the file that puts a program in the application menu, and a
scalable SVG icon (see
[Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)).
`build.sh` writes its own `dsda-doom.desktop` over upstream's. It adds
`StartupWMClass=dsda-doom`, the window's Wayland app id, which is the program's name; the desktop
uses that identifier to match a window to its entry.

The entry keeps upstream's claim on `application/x-doom-wad`, the shared MIME database's type for
`*.wad`, so a WAD file opens in the game.
