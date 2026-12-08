## About
Trippy is a traceroute and ping in one terminal program, `trip`. A traceroute lists the routers,
called hops, that your packets pass through on the way to a host. Trippy traces the route to a
host continuously and shows, for each hop, the loss, latency and jitter.

Trippy is written in Rust. It is built from its
[Rust vendor bundle](../../../../docs/kdos/05-developer/writing-ports.md#vendoring),
an archive that holds the source of every library it depends on, so the build runs with no network.

## Flags
- `--generate-man` — makes `trip` print its own manual page, rendered from its command-line
  definition. `build.sh` runs the program it has just built with this flag to write `trip.1`. The
  three `--generate bash|zsh|fish` runs after it write the shell completions the same way.

## Notes
`trip` opens raw sockets, which Linux allows only with `CAP_NET_RAW`. That is a capability, one of
the separate powers Linux divides root's privilege into. The package installs `trip` with neither
a setuid bit nor a file capability, so you have two choices:

- run it as root; or
- grant the capability yourself with `setcap CAP_NET_RAW+p /usr/bin/trip`, which upstream's
  privileges guide documents. `trip` raises the capability into its effective set itself and drops
  it once the sockets are open.

See
[setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries).
Its `--unprivileged` mode is supported on macOS only, so on KDOS it is not a way round the
capability.

A reinstall or upgrade of the package replaces `/usr/bin/trip` and with it any capability set on
the file, so the `setcap` has to be run again.
