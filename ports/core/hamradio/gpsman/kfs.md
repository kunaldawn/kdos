## About
GPSMan moves waypoints, routes and tracks between the computer and a Garmin, Lowrance or Magellan GPS
receiver. [xastir](#port-xastir) downloads through it. A second source, gpsmanshp, lets it read and
write Shapefiles.

## Patches
- `gpsman-system-paths.patch` — Loads the program's files from `/usr/share/gpsman`, and not from the current
  directory.
- `gpsmanshp-tcl9.patch` — Ports the extension to Tcl 9.

## Notes
- **Nothing here has a usable build system.** `build.sh` copies the script and compiles `gpsmanshp.c`
  itself. The other C file there is a separate program.
- **The Tcl version is written out**, in `-ltcl9.1` and `tclsh9.1`. Both change when [tcl](#port-tcl) moves to
  a new series. The `tclsh9.1` line fails the build when the extension does not load.
