## About

GeoClue tells a program where the machine is, from Wi-Fi networks, the modem, a GPS feed or a fixed
location. [xdg-desktop-portal](#port-xdg-desktop-portal)'s Location portal asks it. KDOS runs it
[with no consent agent](../../../../docs/kdos/03-architecture/session.md#access-and-what-it-unlocks).

## Flags

- `-Dintrospection=false`, `-Dvapi=false` — Builds neither binding of `libgeoclue`.
- `-Ddemo-agent=false` — Builds no consent dialog; the portal has its own.
- `-Ddbus-srv-user=geoclue` — Runs the service as `geoclue`, not root. The name also goes into the
  bus policy and the polkit rule for the modem.

## Patches

- `no-agent.patch` — Answers a client at once when the `[agent]` whitelist is empty, where upstream waits for a consent agent without a timeout.

## Notes

The whitelist in `/etc/geoclue/conf.d/90-kdos.conf` must stay empty: the patch tests for that, and
with an entry there the portal's call hangs until D-Bus gives up. With it empty, GeoClue answers any
client; see
[known gaps](../../../../docs/kdos/06-reference/known-gaps.md#a-boxed-application-is-given-your-location-without-being-asked).

`postinstall.sh` makes the `geoclue` account. D-Bus does not start a service whose `User=` does not
exist, so without the account every request fails.
