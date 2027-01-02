## About

[Elisa]{.idx} is KDE's player for the music on the machine, and the one that opens audio files in
KDOS. It plays through [dragon-media-backend](#port-dragon-media-backend).

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6DBus=ON` — This and the four like it stop the build on a missing
  library. Upstream drops media keys, tag reading or the shortcuts dialog in silence.
- `-D CMAKE_DISABLE_FIND_PACKAGE_UPNPQT=ON` — Broken upstream, and not a port.

## Notes

Upstream's `Fetch` option downloads Dragon Media Backend, so leave it off: the port must be there,
at 0.90.0 or later.

`build.sh` replaces the desktop entry. Upstream's says `StartupWMClass=elisa`, and the window's app
id is `org.kde.elisa`. Keep upstream's `MimeType=` list when you update it, because the default
music player needs it.

Album covers in some formats need [kimageformats](#port-kimageformats) at run time.
