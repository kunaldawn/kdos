## About

Xastir is a client for APRS, the Automatic Packet Reporting System, which amateur radio stations
use to share positions, weather and short messages. Xastir draws what it receives on a map:
stations, objects, weather and messages. It can receive them from three sources:

- a TNC (terminal node controller), the modem that sits between a computer and a radio;
- [direwolf](#port-direwolf), a modem that runs as software and uses the sound card;
- the APRS-IS network, which carries APRS traffic over the internet.

It also sends position reports and messages.

Xastir is a Motif program, and Motif is a toolkit for the X Window System. It therefore runs under
[Xwayland](../../../../docs/kdos/06-reference/glossary.md#xwayland)
([principles](../../../../docs/kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out)).

## Flags

- `--with-libcurl` — Fetch online maps and data through [curl](#port-curl).
- `--with-nominatim` — Geocode addresses, which means turning an address into map coordinates,
  through the Nominatim service. It needs curl and [cjson](#port-cjson).
- `--with-libproj` — Map projections through [proj](#port-proj).
- `--with-shapelib` — Vector maps (Shapefiles and dbfawk) through [shapelib](#port-shapelib).
- `--without-ax25` — Leave out the kernel AX.25 socket interface. The [linux](#port-linux)
  source tree carries no AX.25 protocol (there is no `net/ax25/`), so there are no AX.25
  sockets. A TNC is reached through the KISS serial and network interfaces, which is also how
  direwolf connects.
- `--with-gpsman` — Download from a GPS receiver through [gpsman](#port-gpsman).
- `--without-festival` — No speech output, because Festival is not a port.
- `--with-geotiff` — GeoTIFF maps through [libgeotiff](#port-libgeotiff) and libtiff.
- `--with-map-cache` — Cache downloaded map tiles in Berkeley DB ([db](#port-db)).
- `--with-graphicsmagick` — Draw image maps (tiled OpenStreetMap and georeferenced pictures)
  through [graphicsmagick](#port-graphicsmagick). `--without-imagemagick` keeps the configure
  from falling back to ImageMagick when GraphicsMagick is not found; it refuses ImageMagick 7 as
  too new in any case.
- `--without-postgis` — No PostgreSQL/PostGIS database back end; `--without-mysql` likewise
  leaves out MySQL.
- `--without-libgc` — Do not link the Boehm garbage collector (libgc). This is the configure's
  default.

## Notes

The source is a tag archive, a snapshot of the source repository. It carries no `configure`
script, the script that inspects the system and prepares the build. `build.sh` therefore starts
with `autoreconf -fi`, which generates one.

Most of the `--with-` switches above do not fail the configure when their library is missing.
They quietly build an Xastir without the feature. To catch that, the `grep -q` lines after the
configure read `config.h`, the file where the configure records what it found. They stop the
build unless shapelib, proj, curl, cJSON, GraphicsMagick, GPSMan, GeoTIFF and the map cache were
all found.

Xastir ships no desktop entry, the file that puts a program in the application menu. `build.sh`
writes one and rasterises `symbols/icon.svg` (draws it as pixels) into hicolor PNGs. Xastir's Xt
application class is `Xastir`. That is the X11 window class Xwayland reports, and so it is the
entry's `StartupWMClass`, the name the desktop uses to match the window to the entry.
