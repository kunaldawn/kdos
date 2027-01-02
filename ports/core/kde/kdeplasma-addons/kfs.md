## About

kdeplasma-addons is the second half of Plasma's widgets: weather, timer, notes and others, KRunner
plugins, wallpapers, window switchers, the desktop cube, and `kameleon`, which colours a keyboard's
LEDs.

## Flags

- `-D CMAKE_DISABLE_FIND_PACKAGE_Qt6WebEngineQuick=ON` — leave out the dictionary and web browser
  widgets, which would put [qt6-qtwebengine](#port-qt6-qtwebengine) on the installation medium.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_ICU=ON` — stop without [icu](#port-icu); upstream then drops the
  Chinese, Hebrew, Islamic and other calendars.

## Notes

`build.sh` deletes two parts that cannot work, and there is no switch for either: the Comic Strip
widget, whose comics come from a downloader KDOS turns off, and the APOD picture provider, which
cannot read NASA's page. `potd-default-provider.patch` changes the default that named it.

Unpack the vendor bundle beside the keyboard helper, as `vendordir` says; cargo runs there.

The helper compiles its own copy of hidapi from the `hidapi` crate, so the [hidapi](#port-hidapi)
port's updates do not reach it.

[qt6-qt5compat](#port-qt6-qt5compat) stays in `depends`: the configure does not look for it, and two
window switchers fail to load without it.
