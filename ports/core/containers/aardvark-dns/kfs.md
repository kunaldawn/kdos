## About
aardvark-dns is the DNS server of a podman network. DNS is the service that turns a name into a
network address, and this server is what lets one container reach another by its name.

netavark, podman's network backend, starts it for networks that have DNS enabled. It listens on the
bridge's own address and answers the containers' queries for each other's names: `A` and `AAAA`
records, which hold IPv4 and IPv6 addresses, and `PTR` records for the reverse lookup of their
addresses. It forwards any other query to the configured resolvers.

Podman finds it as a helper program, at `/usr/libexec/podman/aardvark-dns`.

## Patches
- `musl-close-range.patch` — When it starts, aardvark-dns closes every file descriptor it inherited above standard error by calling `libc::close_range()`. On Linux the Rust `libc` crate declares that function for glibc targets only, not for musl, the C library KDOS is built on. The patch makes the same call as a raw system call, `libc::syscall(libc::SYS_close_range, …)`, which the crate does declare for musl.

## Notes
aardvark-dns is built from a vendor bundle, `aardvark-dns-vendor-<version>.tar.xz`: an archive of
the Rust crates (libraries) it depends on, so that the build needs no network. `ports/fetch` makes
it with `cargo vendor`; see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

The patch touches only aardvark-dns's own `src/main.rs`, not a vendored crate, so cargo's
checksums of the vendored files are unaffected.
