## About

Starship draws the shell prompt, the text a shell prints before each command you type.

On KDOS the system `bash.bashrc` runs `starship init bash` whenever `starship` is installed and
falls back to a plain prompt otherwise. The prompt reads `~/.config/starship.toml`, whose palette
block `kdos theme` rewrites with the active colour scheme (see
[Theming](../../../../docs/kdos/02-user-guide/theming.md#what-changes-when)). The copy a new
account gets from `/etc/skel` gives starship's `container` module a format, so a shell inside a
box shows the container's name in the prompt.

## Notes

Starship is written in Rust. Its build tool is cargo, and the libraries it depends on are called
crates. The build has no network, so the crates come from the vendor bundle,
`starship-vendor-<version>.tar.xz`, which `ports/fetch` makes with `cargo vendor` (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)). The bundle carries
three things:

- the `vendor/` directory;
- the `.cargo/config.toml` that points cargo at it;
- the `Cargo.lock` it was resolved against.

`build.sh` unpacks the bundle into the top of the source tree, where cargo runs and finds the
configuration. It builds with `--frozen --offline`, so a crate missing from the bundle stops the
build instead of being fetched.

The `RUSTFLAGS` line is the tree's rule for every Rust port: `-crt-static` links the program
against the system's shared musl, the C library KDOS uses, rather than statically (see
[rust](../../../../docs/kdos/05-developer/writing-ports.md#rust)).
