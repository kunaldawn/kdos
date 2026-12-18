## About

GeoClue is a geolocation service: it tells a program where the machine is. It works the position
out from Wi-Fi networks, the cellular modem, a GPS feed, the IP address or a fixed location.
Programs reach it over D-Bus, the message bus that programs use to call one another. A program
asks GeoClue on the system bus, the bus shared by the whole machine, and GeoClue answers.

KDOS carries it because xdg-desktop-portal's Location portal asks it. A portal is how a
sandboxed application asks the host for something it cannot do itself. `libgeoclue`, the
convenience library for clients, is what [xdg-desktop-portal](#port-xdg-desktop-portal) links to
make that request. How the service runs on KDOS, with no consent agent, is in
[Access, and what it unlocks](../../../../docs/kdos/03-architecture/session.md#access-and-what-it-unlocks).

## Flags

- `--libexecdir=/usr/lib` — Installs the daemon (the background service program) as
  `/usr/lib/geoclue` and the demo programs under `/usr/lib/geoclue-2.0/demos`. The same path is
  written into the `Exec=` line of the D-Bus service file, the file that tells D-Bus which
  program to start.
- `-Dlibgeoclue=true` — Builds `libgeoclue`, which the Location portal links.
- `-Dintrospection=false`, `-Dvapi=false`, `-Dgtk-doc=false` — Generates no GObject
  introspection data, no Vala bindings and no API reference for `libgeoclue`. Upstream turns all
  three on by default.
- `-Dwifi-source=true`, `-D3g-source=true`, `-Dcdma-source=true`, `-Dmodem-gps-source=true`,
  `-Dnmea-source=true`, `-Dstatic-source=true`, `-Dip-source=true`, `-Dcompass=true` — Builds
  every location source. These are upstream's defaults. They are named so that the recipe shows
  the set the service is built with. Where each source gets its data:
  - the Wi-Fi and 3G sources ask beaconDB, upstream's default lookup service, over libsoup;
  - the 3G, CDMA and modem GPS sources read [modemmanager](#port-modemmanager);
  - the NMEA source finds a GPS feed on the local network through [avahi](#port-avahi);
  - the compass is `iio-sensor-proxy` on the bus;
  - the static source reads `/etc/geolocation`.
- `-Denable-backend=true` — Builds the service itself, and not only the client library.
- `-Ddemo-agent=false` — Builds no demo agent. The demo agent is upstream's consent dialog,
  shown as a notification. On KDOS the question is the portal's own access dialog.
- `-Ddbus-srv-user=geoclue` — Runs the service as the `geoclue` account and not as root. The
  account name is written into these files:
  - the D-Bus service file, as its `User=` line;
  - the bus policy, which lets only that account and root own the name
    `org.freedesktop.GeoClue2`, and lets that account ask `wpa_supplicant` for a scan, which is
    what the Wi-Fi source reads;
  - the polkit rule that lets the account switch on a modem's location through ModemManager.

## Patches

- `no-agent.patch` — Lets a client through when the configuration whitelists no agent at all. An agent is the program that asks the user for consent on GeoClue's behalf. Upstream holds every `GetClient` call until a consent agent for the caller's user registers, with no timeout. With no agent present it also makes `Start` wait out an agent start-up delay before it decides. With an empty `[agent]` whitelist no agent can ever register, so the portal's call would wait until D-Bus gave up on it. Whenever the whitelist is empty, the patch skips the wait in `gclue-service-manager.c` and completes `Start` at once in `gclue-service-client.c`.

## Notes

`build.sh` writes `/etc/geoclue/conf.d/90-kdos.conf`, which the service reads after its main
configuration. The file does two things:

- It empties the `[agent]` whitelist. That is the condition `no-agent.patch` tests.
- It gives the portal's section, `[xdg-desktop-portal]`, the settings `allowed=true` and
  `system=true`, so the Location portal is treated as a system component for every user.

The result is that GeoClue answers any client on the system bus that is not refused by name; see
[known gaps](../../../../docs/kdos/06-reference/known-gaps.md#a-boxed-application-is-given-your-location-without-being-asked).

`postinstall.sh` makes the `geoclue` account. It makes it under `PKG_ROOT`, the root the package
is being installed into. `dbus-daemon-launch-helper` refuses to start a service whose `User=`
does not exist, so without the account the first client's request fails. The account's home is
`/nonexistent`, because geoclue writes no files. The hook creates the account only when
`etc/passwd` lacks it. It then sets the home with `usermod` whether it created the account or
not, so a tree that already had a `geoclue` account with another home is given `/nonexistent` as
well. Upstream installs a `sysusers.d` file for the same account. `build.sh` removes it together
with the `systemd` directory, because both belong to systemd.

`where-am-i`, the demo client, stays installed as a command under `/usr/lib/geoclue-2.0/demos`.
Its desktop entry, which upstream marks `NoDisplay=true`, is removed.

There is no init script. D-Bus starts the service when the first client asks, and the service
exits after a minute with no clients.
