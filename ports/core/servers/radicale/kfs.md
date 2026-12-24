## About

Radicale is a small server written in Python for CalDAV and CardDAV, the protocols calendar and
contact programs use to share their data. It gives the machines on a LAN shared calendars, task
lists and address books, with no account anywhere outside it. It keeps everything as files under
`/var/lib/radicale/collections`.

The package adds a service script, `77_radicale`. It runs Radicale as the `radicale` account under
the supervisor, the program that starts a service and starts it again if it stops. Other machines
reach it on port 5232 once the firewall's `caldav` name is on (see
[Opening a service](../../../../docs/kdos/02-user-guide/administration.md#opening-a-service)).

## Flags

- `--prefix=$_home` — Install Radicale and the three Python packages it needs from its bundle into
  a prefix of its own, `/usr/lib/radicale`, instead of the shared `site-packages`, the directory
  where Python looks for installed packages. vobject is also vendored into `site-packages` by
  [khard](#port-khard), and two packages owning one path is a conflict that stops the install.
  Under the prefix nothing else can own defusedxml, libpass or vobject (see
  [Who owns a file](../../../../docs/kdos/03-architecture/packaging.md#who-owns-a-file)).
- `--no-deps`, `--no-index`, `--find-links=vendor` — Install exactly the named distributions from
  the unpacked bundle and nothing from the network. requests, packaging, dateutil, pytz and six are
  ports, found in the shared `site-packages` through `depends`.
- `--no-build-isolation` — Build with the hatchling and setuptools already in the build root.

## Notes

The bundle, `radicale-vendor-<version>.tar.xz`, is what the recipe's `pypackages` key names:
defusedxml and a pinned libpass and vobject, downloaded without resolving dependencies, plus their
build requirements (see
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys)).

vobject is pinned below its latest release. The latest release reads its own version by importing
the package, and that imports dateutil. The isolated environment in which a source-only download
builds metadata has no dateutil, so the fetch fails. The pinned release declares its version
statically.

libpass is pinned at 1.9.4, the last release built with hatchling. From 1.9.5 it builds with
`uv_build`, which is written in Rust and is not a port, and pip cannot build its metadata without
it.

pika, which Radicale declares, is imported only by its RabbitMQ hook, a plugin loaded by name from
the configuration. There is no RabbitMQ port for it to talk to, and pika is not installed.

`/usr/bin/radicale` is a wrapper script. It asks Python for the `site-packages` path under
`/usr/lib/radicale`, puts it on `PYTHONPATH`, and runs the real entry point from
`/usr/lib/radicale/bin`.

The shipped `/etc/radicale/config` serves the LAN with accounts. Upstream's default listens on
localhost and lets no one in. The shipped file does three things:

- It listens on every address on port 5232.
- It takes accounts from `/etc/radicale/users`, one `name:hash` line each (a hash that
  `openssl passwd -6` writes).
- It names upstream's `owner_only` rights outright, so each account reaches only its own
  collections.

Upstream's full `config` and `rights` examples go to `/usr/share/doc/radicale/`.

The service skips itself until the `radicale` account exists and `/etc/radicale/users` has a line.
With no account there is nobody to let in, and the port would otherwise be held open for nothing.
`setpriv` runs Radicale as its account; it stays in the foreground and logs to standard error,
which the supervisor keeps.

`postinstall.sh`, the script that runs when the package is installed, creates the account and
group and gives the account `/var/lib/radicale` with mode 750. The mode is set there because
`kpkgadd` creates every directory 0755, whatever mode it was packaged with. Like the other server
ports it writes under `PKG_ROOT`, the root the package is being installed into, and reads the ids
from that root's own `passwd`.
