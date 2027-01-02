## About

Network UPS Tools watches a UPS and shuts the machine down before the battery runs out. `MODE` in
`/etc/nut/nut.conf` makes the machine a stand-alone host, a server or a client; see
[Administration](../../../../docs/kdos/02-user-guide/administration.md).

## Flags

- `--with-statepath=/run/nut` — Where the drivers' sockets go.
- `--with-udev-dir=/usr/lib/udev` — Upstream's `auto` installs the USB rules only where the build
  machine has a udev directory.
- `--with-serial` — This and the nine after it make each driver family's library a requirement.
  Upstream drops a family whose library is missing.
- `--with-nut-scanner` — Builds the program that finds a UPS.
- `--with-dev` — Installs the client libraries and headers.
- `--with-doc=man=dist-auto` — Installs the tarball's manual pages and no HTML.
- `--without-cgi`, `--without-nut_monitor`, `--without-pynut`, `--without-nutconf` — Leaves out the
  web pages, the Python programs and `nutconf`.

## Notes

Nothing starts until `nut.conf` has a `MODE`. Upstream's `.sample` files are installed as they are.

The programs run with `-F`, in the foreground, because `ksvc` supervises them.

`/run/nut` must belong to `nut` before the drivers start, and they cannot create it. The init script
does.

`postinstall.sh` makes the `nut` account in the tree being installed into, and puts it in `dialout`
for serial UPSes. An account that exists already is not added to that group.
