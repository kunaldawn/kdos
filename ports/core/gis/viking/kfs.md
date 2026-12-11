## About

Viking manages GPS data on maps: tracks (the recorded path of a GPS receiver), waypoints (single
named positions) and routes (planned paths). It reads, edits and writes them in GPX and KML
itself, draws them over OpenStreetMap and other tile layers, and follows a live position from
[gpsd](#port-gpsd).

Two kinds of file go through external programs that Viking runs from the path, the list of
directories the system searches for programs. GeoJSON goes through `togeojson` and `togpx`, and
the formats GPSBabel converts go through `gpsbabel`. None of the three is a port.

The port builds Viking's GTK 3 interface. Maps work offline from MBTiles files and from the tile
cache Viking keeps of what it has downloaded.

## Flags

- `--disable-gtk2` — Builds the GTK 3 interface rather than the GTK 2 one. Upstream's default,
  named.
- `--disable-deprecations` — Upstream's default, named: adds no extra `-D…_DISABLE_DEPRECATED`
  definitions, which make the build warn about deprecated GLib and GTK calls.
- `--disable-bing`, `--disable-google`, `--disable-terraserver`, `--disable-expedia`,
  `--disable-bluemarble`, `--disable-geonames`, `--disable-geocaches`, `--disable-dem24k` —
  Leave out map, search and download sources that are online services or need an account: Bing
  and Google maps, Terraserver and Expedia imagery, NASA's Blue Marble, GeoNames search, the
  geocache acquire tool, and the USGS 24k DEM download, which also needs a `dem24k.pl` script on
  the path. Bing, Google, Blue Marble and GeoNames are on by default upstream.
- `--enable-openstreetmap` — Builds the OpenStreetMap tile layers and search. Upstream's default.
- `--disable-osm-auth`, `--disable-oauth` — Builds no authenticated OpenStreetMap access for
  uploading traces, and no OAuth 1.0a support, which needs liboauth, not a port. Both are off by
  default upstream.
- `--enable-geoclue` — Asks [geoclue](#port-geoclue) for the machine's position.
- `--enable-geotag` — Geotags photographs, that is, stores a position in them, and reads the
  positions they hold, through [gexiv2](#port-gexiv2).
- `--enable-realtime-gps-tracking` — Follows a live position from gpsd. Configure stops if
  `gps.h` or libgps is missing.
- `--enable-bzip2`, `--enable-magic`, `--enable-mbtiles`, `--enable-zip`, `--enable-xz` — Open
  bzip2-, zip- and xz-compressed files, detect file types through libmagic from
  [file](#port-file), and read MBTiles map files through SQLite.
- `--enable-nettle` — Computes MD5 checksums through [nettle](#port-nettle). Viking uses them
  only to name the thumbnail files of geotagged images. `nettle4.patch` is what lets it build.
- `--enable-nova` — Provides sunrise, sunset and moon-phase data through
  [libnova](#port-libnova).
- `--disable-mapnik` — Builds no Mapnik rendering layer, which is on by default, because Mapnik
  is not a port.
- `-g0` — Tells the compiler to write no debugging information. Viking's `src/Makefile.am` and
  `src/icons/Makefile.am` put `-g`, which asks for it, in `AM_CFLAGS`, and automake places
  `AM_CFLAGS` before `CFLAGS` on the compiler's command line. The `-g0` at the end of `CFLAGS`
  comes later and cancels it (see
  [What kpkg does around build.sh](../../../../docs/kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh)).

"Upstream's default, named" means Viking would choose the same value by itself, and the recipe
writes it out so the choice is visible. Each `--enable-` above is also upstream's default, named.
Each that needs a library stops configure, the script that checks the system before the build,
with an error when the library is missing. The one exception is zip support: configure turns it
off with only a warning when pkg-config finds no libzip of the version it asks for.

## Patches

- `nettle4.patch` — Moves Viking's MD5 from nettle's `md5-compat.h` to nettle's own interface, `nettle/md5.h`: `struct md5_ctx` with `md5_init()`, `md5_update()` and `md5_digest()` in `src/md5_hash.c`, and the same header in the check in the generated `configure`. The tree's nettle installs no `md5-compat.h`, and configure stops at that check without the patch.

## Notes

The build generates the manual page, `viking.1`, from Viking's DocBook help. It runs
`xsltproc --nonet`, which forbids network access, and names the DocBook stylesheets by their
`http://docbook.sourceforge.net/…` URL. That URL resolves offline through the XML catalog of
[docbook-xsl](#port-docbook-xsl), a table that maps such addresses to files on disk. Both that
port and [libxslt](#port-libxslt) are in `depends` for the page.

Upstream's install does not put `viking-128.png` or `org.viking.Viking.appdata.xml` in place.
They are only in its distribution archive, so `build.sh` installs them.

`build.sh` also writes the desktop entry, the file that puts Viking in the application menu. It
sets `StartupWMClass=viking`, the Wayland app_id GTK 3 takes from the program's name. The app_id
is the name a window reports for its application.
