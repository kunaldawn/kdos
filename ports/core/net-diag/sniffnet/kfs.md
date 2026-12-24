## About

Sniffnet is a graphical network monitor, written in Rust with the iced toolkit. It captures packets
through [libpcap](#port-libpcap) and shows the traffic grouped by host, service, program and
country. The lookups of a country and of an ASN (the number that identifies the network an address
belongs to) come from databases upstream embeds in the binary.

The port installs the program, its icons and a desktop entry, the file that puts a program in the
application menu. `build.sh` writes that entry itself, with a bare `Exec=sniffnet`, a `TryExec`
line and the `Network;Monitor;` categories, in place of upstream's
`resources/packaging/linux/sniffnet.desktop`.

## Notes

The build is offline. `sniffnet-vendor-<version>.tar.xz` is the vendor bundle: it holds every
crate, which is Rust's word for a library the program depends on. `ports/fetch` produces it with
`cargo vendor` when it sees `vendoring = rust` in the recipe. The bundle carries its own
`sha256 =` line, so a regenerated bundle that resolves differently is refused. See
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

The binary carries its own copy of AWS-LC, a cryptography library. The crate `reqwest` pulls in
rustls, whose crypto provider is `aws-lc-rs` over `aws-lc-sys`, and that compiles AWS-LC into the
program. The copy is listed in `/usr/share/kdos/bundled.txt` with the version the vendored source
states. A version bump that regenerates the bundle must rewrite that row; see
[Bundled copies](../../../../docs/kdos/03-architecture/packaging.md#bundled-copies).

Sniffnet asks GitHub for its latest release when the window starts, unless its settings turn the
check off. With `sniffnet-no-update-check.patch` it sends no such request and shows no release
status.

Capturing needs raw-socket privilege, which an ordinary user does not have, and the port grants
none: no setuid bit and no file capability. Run it as root, or give the binary the capability
yourself, as
[setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries)
describes.
