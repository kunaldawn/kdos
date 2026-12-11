## About

GPS Manager (GPSMan) works with the data in a GPS receiver. It transfers waypoints, routes and
tracks to and from Garmin, Lowrance and Magellan receivers, and edits, converts and displays
them. It is written in Tcl/Tk, a scripting language and its graphical toolkit.

The port has a second source, gpsmanshp. It is a Tcl extension that GPSMan loads to read and
write ESRI Shapefiles, a file format for map data, through [shapelib](#port-shapelib).
[xastir](#port-xastir) also uses GPSMan to download from a GPS.

## Patches

- `gpsman-system-paths.patch` — In `gpsman.tcl`, set `SRCDIR` to `/usr/share/gpsman/gmsrc`, where `build.sh` installs the program's Tcl sources, instead of the relative `gmsrc`, a path resolved against the directory GPSMan is started from. The patch also sets the default manual address to empty, because the HTML manual is not installed.
- `gpsmanshp-tcl9.patch` — Port gpsmanshp to the Tcl 9 API. Every command's `Tcl_Obj *CONST objv[]` becomes `Tcl_Obj *const objv[]`, because Tcl 9 drops the `CONST` macro. `GSHPCreateTR` reads the list length from `Tcl_ListObjGetElements` into a `Tcl_Size`, then converts it to the `int` it uses.

## Notes

Neither source has a build system that fits a package, so `build.sh` does the work by hand.

GPSMan is a script, so there is nothing to compile. `build.sh` installs `gpsman.tcl` as
`/usr/bin/gpsman` and copies its Tcl sources, `gmsrc/`, to `/usr/share/gpsman/gmsrc`.

gpsmanshp is compiled by hand:

- Only `gpsmanshp.c` is compiled. The other C file, `gpstr2shp.c`, is a standalone
  GPStrans-to-Shapefile converter and is not built.
- It is linked as a shared object against `-lshp` and `-ltcl9.1`, and installed as
  `/usr/lib/gpsmanshp<version>/gpsmanshp.so`.
- `build.sh` writes a `pkgIndex.tcl` beside it, the file that tells Tcl how to load the
  extension.
- The `tclsh9.1` line then runs `package require gpsmanshp` against the package directory. It
  fails the build unless the extension loads and reports its own version.

The menu icon is made from the GIF logo in the HTML manual. Upstream's logo exists only as GIF,
which the panel does not read, so ImageMagick pads it square and scales it to PNGs in the
hicolor icon theme. `StartupWMClass=Gpsman` is the Tk class, the script's name with its first
letter capitalised.
