## About
iamb is a chat client for the terminal that is driven with vim's keys. It speaks Matrix, an open
standard for chat. It handles rooms, spaces and threads, end-to-end encryption, reactions and
edits, and image previews. A preview is drawn as a picture in a terminal that can show pictures,
and as coloured blocks in one that cannot. All of this goes through the Rust Matrix SDK.

The port installs the program, its two manual pages, `iamb(1)` and the configuration page
`iamb(5)`, and a desktop entry that opens it in a terminal as *Matrix*. The entry is
`NoDisplay=true`, which keeps it out of the application menu. Until `~/.config/iamb/config.toml`
names an account, iamb exits asking for one, so you start it from a prompt.

## Notes
iamb is a Rust program built from a vendor bundle, `iamb-vendor-<version>.tar.xz`. A vendor
bundle is an archive that holds the source of every library the program depends on, so the build
needs no network. `ports/fetch` makes the bundle with `cargo vendor`, and the recipe pins it by
its `sha256`. See [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring) and the
[rust build shape](../../../../docs/kdos/05-developer/writing-ports.md#rust).

The Matrix SDK keeps its state in SQLite through `libsqlite3-sys`, and the tree's environment
points that crate (a Rust library) at the system library. After `cargo build`, `build.sh` checks
that the binary NEEDs `libsqlite3.so.0`, which means it loads the system's SQLite when it starts.
If a crate falls back to compiling its own SQLite, the check fails and the build stops, so the
package never ships a private copy.

TLS has no such switch. The SDK uses rustls with its default provider, AWS-LC, which `aws-lc-sys`
compiles into the binary. That copy has a row in `src/system/kdos-tools/secdb/bundled.txt`, so
`kdos cve` still sees its version; see
[Bundled copies](../../../../docs/kdos/03-architecture/packaging.md#bundled-copies). A version bump
that moves `aws-lc-sys` changes that row too.
