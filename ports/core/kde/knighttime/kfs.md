## About

KNightTime decides when the day ends and the night begins, so that the desktop can change with
the time of day. It has two parts:

- The daemon, `knighttimed`, is a background program. It works the schedule out from sunrise and
  sunset at the machine's location, or from fixed times. It serves the schedule as
  `org.kde.NightTime` on the session bus, the message bus that the programs of one login use to
  call one another.
- The `KNightTime` library is the client side, which subscribes to that schedule.

Night Light in [kwin](#port-kwin) follows the schedule to warm the screen colour. Plasma's
automatic switch between a light and a dark theme follows it too. The settings are
`~/.config/knighttimerc`.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the translation catalogues. kpkg removes
  every non-English catalogue from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-Wno-dev` — Silences the CMake warnings that are meant for the project's own developers.

## Notes

The daemon is started by D-Bus activation, which means the bus starts it on demand. The install
writes `/usr/share/dbus-1/services/org.kde.NightTime.service`. Its `Exec=` line names
`/usr/lib/libexec/knighttimed`, and the session bus runs that program the first time a client
asks for the name. Its `SystemdService=` line is read only by a bus that systemd starts.

The install also puts the systemd user unit that line names, `plasma-knighttimed.service`, under
`/usr/lib/systemd`. `build.sh` removes the directory, since KDOS has no systemd (see
[No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager)).

Sunrise and sunset come from `SunEvents` in [kholidays](#port-kholidays). The location comes from
one of two places:

- You type it in.
- With automatic location on (the default), the daemon asks Qt Positioning's default source
  through [qt6-qtpositioning](#port-qt6-qtpositioning). Its GeoClue plugin asks GeoClue, the
  location service, on behalf of the desktop id `org.kde.knighttimed`. The hidden desktop entry
  the port installs under that name is the identity GeoClue authorises.

When no position source answers, the daemon falls back to the fixed times, 06:00 and 18:00 with a
30-minute transition unless they are changed. It keeps the last position it was given in
`~/.local/state/knighttimestaterc`.
