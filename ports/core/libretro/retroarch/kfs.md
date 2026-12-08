## About

RetroArch is the libretro frontend: the program you start to play games through emulators and
game engines that are built as libretro cores. A core is a library with no interface of its own.
RetroArch gives every core one window, one menu, one set of controller bindings, save states,
shaders and netplay (play with others over a network).

In KDOS the cores, assets, core information files, databases and controller profiles are ports
of their own. They install under `/usr/lib/libretro` and `/usr/share/libretro`, and RetroArch is
pointed at them. Only the core information files and the controller profiles are in `depends`,
the recipe's list of ports that must be installed with this one.

The menu is RGUI, which draws with no asset files. RetroArch therefore runs on the installation
medium without [retroarch-assets](#port-retroarch-assets), 97 MiB installed, or
[libretro-database](#port-libretro-database), 168 MiB; both are in the `games` group. With the
assets installed, Ozone, XMB and GLUI can be chosen under Settings, Drivers, Menu. Without the
database, Import Content's Manual Scan builds a playlist from file names. Scan Directory, which
names a game by its checksum in the database, adds nothing.

## Flags

- `CFLAGS="${CFLAGS/-std=gnu11/}"` — Removes the tree's `-std=gnu11` from `CFLAGS`. The configure
  tests each C++ standard by compiling with `CFLAGS` and `-Werror`, and g++ refuses the C-only
  `-std=gnu11`. With that flag left in, every C++ standard test would fail and the configure
  would turn C++ off. Because `--enable-vulkan` is named and needs C++, the configure would then
  stop with an error. The project sets `-std=gnu99` for its C code itself.
- `--enable-wayland` — Turns on Wayland support. Every switch the build relies on is named, so
  a missing library fails the configure instead of being probed away. The named switches are
  Wayland with `--enable-libdecor` for the window decorations, `--enable-egl`, `--enable-opengl`,
  `--enable-opengl_core` and `--enable-vulkan` for the video drivers, and `--enable-kms` for
  running on a bare console with no compositor (the program that puts windows on the screen).
- `--disable-x11` — Leaves out the X11 video and input drivers. The Wayland driver draws the
  window, so RetroArch needs no Xwayland, the X server KWin starts for programs that have no
  Wayland path.
- `--disable-qt` — Leaves out the Qt companion window; the menu is RetroArch's own.
- `--enable-udev` — Reads gamepads through udev and evdev ([eudev](#port-eudev)).
- `--enable-hid` — Builds RetroArch's low-level HID (Human Interface Device) layer, which is off
  by default. `--enable-libusb`, the joypad driver that reads USB pads directly, is part of it,
  and the configure refuses libusb unless HID is enabled with it.
- `--enable-sdl2` — Builds the SDL 2 video, input, joypad and audio drivers, through
  [sdl2-compat](#port-sdl2-compat); `--disable-sdl` leaves out SDL 1.2.
- `--enable-alsa` — Plays audio through ALSA. `--enable-pulse` and `--enable-pipewire` add the
  PulseAudio and PipeWire back ends.
- `--disable-jack` — Leaves out the other audio back ends: JACK, OSS (`--disable-oss`), the
  RSound and RoarAudio network sound servers (`--disable-rsound`, `--disable-roar`), TinyALSA
  (`--disable-tinyalsa`) and the BSD `audio(4)` driver (`--disable-audioio`).
- `--disable-systemd` — Leaves out systemd integration, because KDOS does not run systemd
  ([principles](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager)).
- `--enable-freetype` — Draws menu and on-screen text with [freetype2](#port-freetype2).
- `--disable-ffmpeg` — Leaves out FFmpeg. RetroArch's recording path and the FFmpeg media core
  do not build against the [ffmpeg](#port-ffmpeg) this tree carries. `--disable-mpv` is
  upstream's default.
- `--enable-networking` — Keeps netplay, which works on a local network with no TLS (the
  encryption that HTTPS uses); `--disable-ssl` leaves out the TLS code.
- `--disable-online_updater` — Turns off every online service, because cores and data come from
  ports. The services are the online updater and its core, core-info and asset downloads
  (`--disable-update_cores`, `--disable-update_core_info`, `--disable-update_assets`),
  RetroAchievements (`--disable-cheevos`), Discord presence (`--disable-discord`) and the OCR
  translation service (`--disable-translate`).
- `--disable-langextra` — Builds no menu translations; the menu is English
  ([language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `--disable-builtinzlib` — Links the system [zlib](#port-zlib) instead of the bundled copy.
- `--enable-builtinflac` — Compiles the bundled FLAC. The CHD disc-image reader decodes through
  the bundled `dr_flac`, which only this path compiles in (`HAVE_DR_FLAC`).
- `--disable-cg` — Leaves out the Nvidia Cg shader runtime. `--disable-caca` and
  `--disable-sixel` (terminal video drivers), `--disable-vg` (OpenVG) and `--disable-videocore`
  (the Raspberry Pi's Broadcom VideoCore) leave out those drivers in the same way.

## Patches

- `database-path.patch` — In the skeleton `retroarch.cfg` that `config.patch` edits, points the content database directory at `/usr/share/libretro/database/rdb`, the directory of the [libretro-database](#port-libretro-database) port.

## Notes

The cheat directory is left at its per-user default. libretro-database installs only its `rdb/`
databases and `cursors/`, with no cheat collection, so there is no system directory to point the
setting at.

`build.sh` removes `retroarch-cg2glsl` and its manual page. The tool converts Nvidia Cg shaders,
which this build cannot load, and it is a Python script nothing here runs.

Upstream's install puts its SVG icon in `/usr/share/pixmaps`, where the entry's
`Icon=com.libretro.RetroArch` already resolves. `build.sh` also renders a 256-pixel PNG from it
with `rsvg-convert` into the `hicolor` theme; that is a second copy the icon lookup does not need
([desktop entries](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)).

Upstream's desktop entry, the file that puts a program in the application menu and says which
file types it opens, is replaced. Upstream's entry claims every ROM type, among them the Game Boy,
Game Boy Color and Game Boy Advance types the [mgba](#port-mgba) entry claims, which would open
those files in whichever entry sorted first. RetroArch opens games from its own menu. The
Wayland app id is `com.libretro.RetroArch`.

`wayland-windowed-size.patch` makes the windowed size RetroArch asks for, 960x720 by default,
the size it falls back to when KWin's configure leaves the size to the client. Without it the
window returns to the 240x256 splash size and the Ozone menu is clipped. The patch is to be
offered upstream.
