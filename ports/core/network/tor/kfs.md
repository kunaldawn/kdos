## About
Tor hides where a connection comes from by passing it through three other machines. This is the
daemon, a SOCKS proxy on `127.0.0.1:9050`. Installing it starts nothing: to run it, copy
`/etc/tor/torrc.sample` to `/etc/tor/torrc`, then `sudo service start tor`.

## Flags
- `--enable-gpl` — Solve the puzzles of an onion service under attack. It puts the build under the
  GPL 3.
- `--enable-lzma`, `--enable-zstd`, `--enable-seccomp` — configure only warns when a library is
  missing; the `readelf` loop stops the build.
- `--disable-libscrypt` — It is not a port. A relay key that another machine encrypted with scrypt
  cannot be opened here.
- `--disable-html-manual` — Install the ready-made manual pages only. `--disable-asciidoc` would
  leave those out too.
- `--disable-unittests` — Build no tests.

## Notes
`postinstall.sh` makes the `tor` account and gives it `/var/lib/tor`, mode 0700. Tor refuses a data
directory that anyone else owns or can read.

`69_tor` starts Tor as root, and `tor-service-defaults-torrc` makes it drop to `tor`. That lets a
relay use a port below 1024. The file is in `/usr/share`, so that `tor` run by hand does not read
it.

`torify` is removed: it needs `torsocks`, which is not a port.

No [firewall](../../../../docs/kdos/04-programs/daemons.md#firewall) name opens the `ORPort` that a
relay needs. A client needs none.
