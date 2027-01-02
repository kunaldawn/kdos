## About

MuseScore Studio writes sheet music, plays it back and prints it. It is a Qt 6 program, installed as
`mscore` with the MS Basic soundfont.

## Flags

- `-D FETCHCONTENT_FULLY_DISCONNECTED=ON` — download nothing; the two `FETCHCONTENT_SOURCE_DIR_`
  settings name the unpacked sources.
- `-D MUSE_APP_BUILD_MODE=release` — the default is `dev`.
- `-D MUSE_COMPILE_USE_UNITY=OFF` — compile each file by itself.
- `-D MUSE_MODULE_UPDATE=OFF`, and the cloud, learn and sampler ones — no online services.
- `-D MUSE_MODULE_VST=OFF` — needs Steinberg's SDK.
- `-D MUSE_MODULE_AUDIO_PIPEWIRE=ON` — off by default.
- `-D MUE_COMPILE_USE_SYSTEM_FLAC=ON`, and the others — link the ports.

## Patches

- `fix-destdir-symlinks.patch` — Makes two links inside `$DESTDIR`, not in the live `/usr`; upstream's pull request 33819.
- `wayland-platform.patch` — Does not force `QT_QPA_PLATFORM=xcb` and the GTK 3 theme, so that the window is a Wayland one.

## Notes

- Keep `-D MUE_BUILD_MUSESOUNDS_QML=ON`, although its module is off; configure stops without the
  target.
- musl declares `stat64` and `off64_t` only with `-D_LARGEFILE64_SOURCE`, so keep it in `CXXFLAGS`.
- On a bump, set `_mnxdom` and `_jsv` to the commits upstream names.
- Without [harfbuzz](#port-harfbuzz) configure tries a download. Without [pipewire](#port-pipewire)
  it only warns and drops the driver.
- mnxdom installs a library and headers that nothing uses. `build.sh` deletes them.
