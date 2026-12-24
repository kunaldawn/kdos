## About

KMix is KDE's sound mixer. It gives you a window of per-channel volume sliders for every card and
stream, a tray icon with a volume popup, and handling of the volume and mute keys through
[kglobalaccel](#port-kglobalaccel).

On KDOS it is an alternative to the Plasma volume applet, not a second one. It starts at login
only once its "Start KMix on desktop startup" setting is ticked (see Patches).

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_PulseAudio=ON` — Requires the PulseAudio backend. This backend
  reaches PipeWire through its PulseAudio server, and it is the one that shows per-application
  streams. Upstream looks for [libpulse](#port-libpulse) as optional and drops the backend
  without an error. With the library required, a missing one stops the configure step.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_ALSA=ON` — Requires the ALSA backend, which handles the hardware
  controls of each card through [alsa-lib](#port-alsa-lib). It is optional upstream, and dropped
  without an error when the library is missing.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Canberra=ON` — Requires the click KMix plays when a volume
  changes, which comes through [libcanberra](#port-libcanberra). It is optional upstream, and
  without the library the volume feedback is not compiled.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Patches

The patch keeps the Plasma volume applet the one volume control in the tray. It turns off two
defaults that must move together. One is the `AutoStart` default in `core/settings.kcfg`. The
other is the fallback in the `X-KDE-autostart-condition` of `desktop/kmix_autostart.desktop`.

Both have to change because two readers share one key. The autostart entry's condition reads the
`AutoStart` key and falls back to its own default when the key is absent. The settings dialog
reads the same key with the default in `settings.kcfg`. KConfig, the KDE settings library, writes
nothing when a value equals its default. With only the entry changed, ticking "Start KMix on
desktop startup" would store nothing and KMix would still not start.

`settings.kcfg` is compiled into the program by `kconfig_compiler`, and upstream has no build
option for either default. The patch is KDOS's own and is not upstream.

## Notes

The OSS backend is compiled whenever the C library headers have `sys/soundcard.h`. OSS is an
older Linux sound interface. With no OSS device the backend finds no mixer and contributes
nothing.

`restore_kmix_volumes.desktop` is a second autostart entry. It runs `kmixctrl --restore` at a
Plasma login. That command restores only volumes KMix itself saved, and returns at once for a
card it has never saved, so it changes nothing until KMix has been used.
