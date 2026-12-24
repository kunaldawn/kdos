## About

Tor relays a connection through three volunteer machines so that the site at the far end cannot
see where it came from and the network in between cannot see where it goes. This port is the `tor`
daemon, a SOCKS proxy on `127.0.0.1:9050` that a program is pointed at, plus `tor-resolve`,
`tor-gencert` and `tor-print-ed-signing-cert`. It is a port and not on the base image (`sudo kdos
update install tor`), and Tor Browser, a separate program, is a catalogue application with a Tor of
its own.

Installing the package starts nothing. Its init script, `69_tor`, is skipped until
`/etc/tor/torrc` exists; the package ships only the commented template `/etc/tor/torrc.sample`.
Copying the template into place, or creating an empty file, is the decision to run a client:

```sh
sudo cp /etc/tor/torrc.sample /etc/tor/torrc
sudo service start tor
```

From then on it starts at every boot until `sudo service disable tor`. Nothing on the machine is
sent through it unless a program is configured to use the SOCKS port (see
[Services](../../../../docs/kdos/02-user-guide/administration.md#services)).

## Flags

- `--enable-gpl` — Build the GPL-licensed proof-of-work code, with which a client solves the
  puzzle an onion service under a denial-of-service attack asks of it. Without it the client
  cannot reach such a service while the defence is on. The build is then covered by the GPL 3,
  which `tor --version` states and the recipe's `license` names.
- `--enable-lzma`, `--enable-zstd` — Directory documents compressed with LZMA and Zstandard,
  through [xz](#port-xz) and [zstd](#port-zstd). configure only warns when either is missing; the
  `readelf` loop after `make` stops the build unless `src/app/tor` needs both libraries.
- `--enable-seccomp` — Compile the `Sandbox 1` option in, through [libseccomp](#port-libseccomp).
  It is off unless the torrc turns it on. The same loop checks the link.
- `--disable-libscrypt` — libscrypt is not a port. Without it `tor --keygen` encrypts a relay's
  offline master key with the OpenPGP iterated hash instead of scrypt, and a key another machine
  encrypted with scrypt cannot be opened here.
- `--disable-systemd` — No `sd_notify` support. KDOS runs no systemd and Tor's start is watched by
  the supervisor, so the library would never be used.
- `--enable-asciidoc`, `--enable-manpage`, `--disable-html-manual` — Install the manual pages and no
  HTML manual. The tarball carries each page already rendered from its asciidoc source, as
  `doc/man/*.1.in`, which configure fills in with the configured paths, so the pages need no
  asciidoc in the build. With `--disable-asciidoc` no page would be installed at all.
- `--disable-unittests` — Leave the test binaries out of the build; the build runs no tests.

## Notes

The service runs as the `tor` account, which `postinstall.sh` makes, with `/var/lib/tor` as its
home and data directory, given to it with mode `0700` by the same hook. Tor refuses a data
directory that another account owns or that others can read. `69_tor` starts `tor` as root with
`--defaults-torrc /usr/share/tor/tor-service-defaults-torrc`, which sets `User tor` and
`DataDirectory /var/lib/tor`: Tor binds its ports and then drops to the account itself, so a relay
can still be told to listen on a port below 1024. Options in `/etc/tor/torrc` override those
defaults. The file lives under `/usr/share` and is read only by the service, so `tor` run by hand
from an ordinary account reads no `User` line and keeps its data in `~/.tor`.

`--RunAsDaemon 0` keeps Tor in the foreground under `supervise` whatever the torrc says, and with no
`Log` line it logs notices to standard output, which the supervisor sends to syslog.

`torify` and its manual page are removed from the package. Upstream installs it as a wrapper around
`torsocks`, which is not a port, so it could only print that `torsocks` is missing.

A relay or bridge needs its `ORPort` reachable from the internet, and no
[firewall](../../../../docs/kdos/04-programs/daemons.md#firewall) name opens one. A client needs no
open port.
