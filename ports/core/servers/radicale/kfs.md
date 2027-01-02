## About
Radicale shares calendars, tasks and contacts over CalDAV and CardDAV, and keeps them as plain files. Each
account sees only its own. The `caldav`
[firewall name](../../../../docs/kdos/02-user-guide/administration.md#opening-a-service) opens port 5232.

## Flags
- `--prefix=$_home` — [khard](#port-khard) also installs vobject in the shared `site-packages`, and two
  packages cannot own one file, so this port has its own directory.

## Notes
Two pins in `pypackages` must stay, or `make fetch` fails:

- vobject 0.9.8: later releases import dateutil to find their own version, and pip has none while it
  reads the metadata.
- libpass 1.9.4: from 1.9.5 it builds with `uv_build`, which is not a port.

pika is left out. Only the RabbitMQ hook imports it, and RabbitMQ is not a port.

`/usr/bin/radicale` is our wrapper. It puts the private directory on `PYTHONPATH`.

The service skips itself until `/etc/radicale/users` has a line, `name:hash`. `openssl passwd -6` writes
the hash.

`postinstall.sh` sets the mode of `/var/lib/radicale` to 750, because `kpkgadd` creates every directory
0755.
