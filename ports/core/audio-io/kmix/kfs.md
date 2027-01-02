## About

KMix is KDE's sound mixer: a volume slider for every channel of every card and stream, and a tray
icon. On KDOS it is an alternative to the Plasma volume applet, and starts at login only when its
"Start KMix on desktop startup" setting is ticked.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_PulseAudio=ON` — the backend that shows each application's stream;
  without the library upstream drops it silently.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_ALSA=ON` — the same for the backend with each card's hardware
  controls.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Canberra=ON` — the same for the click when the volume changes.

## Notes

- The patch changes the `AutoStart` default in two places, `core/settings.kcfg` and
  `desktop/kmix_autostart.desktop`. Keep them equal: KConfig does not write a value that is its
  default, so with only one changed, ticking the setting would store nothing and KMix would still
  not start.
- `restore_kmix_volumes.desktop` also runs at login. It does nothing until KMix has saved a volume.
