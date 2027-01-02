## About

KClock has alarms, timers, a stopwatch and world clocks. Its daemon `kclockd` starts at login, so an
alarm rings with the window closed.

## Notes

- It links Qt's private API for the popup over the lock screen. Rebuild it with every Qt release.
- The autostart entry names the icon `kclock`, which upstream does not install. `build.sh` links it.
- [ocean-sound-theme](#port-ocean-sound-theme), the default sound, and [kcmutils](#port-kcmutils)
  are needed only at run time.
