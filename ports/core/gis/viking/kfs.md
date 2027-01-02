## About

Viking edits GPS tracks, waypoints and routes over OpenStreetMap tiles, and follows a live position
from [gpsd](#port-gpsd). It works offline from MBTiles files and its tile cache. It converts GeoJSON
and GPSBabel's formats through programs that are not ports.

## Flags

- `--disable-bing`, `--disable-google`, `--disable-bluemarble`, `--disable-geonames` — Leaves out
  online services that upstream builds by default.
- `--disable-mapnik` — Mapnik is not a port.
- `-g0` — Cancels the `-g` in Viking's own `AM_CFLAGS`.

## Patches

- `nettle4.patch` — Takes MD5 from nettle's `nettle/md5.h`. The [nettle](#port-nettle) port has no `md5-compat.h`, and the configure stops there.

## Notes

Without libzip the configure warns and turns zip support off. Every other missing library stops it.

The manual page is built offline through the XML catalog of [docbook-xsl](#port-docbook-xsl), so
that port and [libxslt](#port-libxslt) stay in `depends`.

Upstream's install leaves out the 128-pixel icon and the AppStream file, so `build.sh` installs
them.
