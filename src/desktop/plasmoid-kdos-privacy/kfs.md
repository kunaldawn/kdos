## About

Privacy Lamps, in the system tray, light while a program uses the microphone, the camera or the screen, and
name it with its box. A click mutes or stops it.
See [Privacy lamps](../../../docs/kdos/04-programs/plasma-shell.md#privacy-lamps).

## Notes

- The applet finds nothing itself. It keeps `kdos privacy --watch --json` running and reads one line for
  each change. When that exits, the applet starts it again, waiting longer each time it fails quickly.
- Exit status 2 means that the installed `kdos` has no `privacy` command. The tooltip says so, and the
  applet does not try again.
- A line of an unknown version is ignored, so the lamps stay dark and never show something wrong.
- An id that starts with `-` would be read as an option when it goes back to `kdos`, so such an entry is
  dropped.
- `EnabledByDefault` and a notification category put it in every tray. No layout names it.
- Plasma's own microphone and camera indicators do not name the box. Each desk in
  [kdos-plasma-look](#port-kdos-plasma-look) hides them; a new desk must do so too.
