## About

RetroArch is the program that plays games through libretro cores. The cores and their data are ports
of their own. Its menu is RGUI, which needs no asset files, so it works without
[retroarch-assets](#port-retroarch-assets) and [libretro-database](#port-libretro-database).

## Flags

- `CFLAGS="${CFLAGS/-std=gnu11/}"` — configure tests C++ with `CFLAGS`, and g++ refuses
  `-std=gnu11`; Vulkan then stops the build.
- `--enable-wayland` — This and the other `--enable-` switches make a missing library an error.
- `--disable-x11`, `--disable-qt` — Use the Wayland window and RetroArch's own menu.
- `--enable-hid` — configure refuses `--enable-libusb` without it.
- `--disable-ffmpeg` — It does not build against the tree's [ffmpeg](#port-ffmpeg).
- `--disable-online_updater` — With the other online services: cores and data come from ports.
- `--enable-builtinflac` — Disc images in CHD format need the bundled decoder.
- `--disable-langextra` — Build no translations of the menu.

## Patches

- `database-path.patch` — Points the skeleton `retroarch.cfg` at the files of [libretro-database](#port-libretro-database).

## Notes

- **The desktop entry claims no file types.** Upstream's claims every ROM type, among them those of
  [mgba](#port-mgba), and either program could then open them.
- **`wayland-windowed-size.patch`** is to be offered upstream. Without it the window shrinks to the
  size of the splash screen, and the menu is cut off.
- **Scan Directory** finds nothing without libretro-database; Manual Scan works.
