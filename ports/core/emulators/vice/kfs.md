## About
VICE emulates the 8-bit Commodore machines: the C64, C128, VIC-20, Plus/4, PET and CBM-II, each as a
program of its own. `vsid` plays C64 music files. It uses SDL 2 through
[sdl2-compat](#port-sdl2-compat).

## Flags
- `DOS2UNIX=true` — configure refuses to run without `dos2unix`, which only a release archive needs.
- `--enable-sdl2ui` — Build the SDL 2 program. The GTK 3 one needs an X11 window inside it.
- `--with-sdlsound`, `--with-alsa`, `--with-pulse`, `--with-flac`, `--with-vorbis`, `--with-mpg123`,
  `--with-lame`, `--with-gif`, `--with-resid`, `--with-fastsid` — Stop on a missing library; some
  are off by default.
- `--without-libcurl` — Only an emulated Wi-Fi module uses it.
- `--without-portaudio` — The sampler then reads audio files only.
- `--enable-midi` — Build MIDI through ALSA.
- `--disable-realdevice`, `--disable-ethernet` — Leave out real Commodore drives and the network
  cartridge, which needs root.
- `-g0` — Cancel configure's own `-g`. `${CFLAGS/-O2/-O3}` keeps its `-O3`.

## Notes
Keep `sdl-create-state-dir.patch`. The program crashes before its window appears when
`~/.local/state/vice` does not exist.

configure refuses any switch it does not list itself, so `--disable-static` cannot be passed.

[xa](#port-xa) is a real need: it assembles the player that `vsid` loads.

The SDL build installs no icons or desktop entries. `build.sh` writes one for each machine.
