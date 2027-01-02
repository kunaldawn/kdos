## About
aardvark-dns is the DNS server of a podman network: it lets one container reach another by name.
[netavark](#port-netavark) starts it from `/usr/libexec/podman`, and it forwards every other query to
the configured resolvers.

## Patches
- `musl-close-range.patch` — Calls `close_range` as a raw system call, because Rust's `libc` crate declares the
  function for glibc only.
