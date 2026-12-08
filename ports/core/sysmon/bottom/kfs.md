## About

bottom is a system monitor for the terminal, and its command is `btm`. It draws graphs of
processor, memory, network and disk use beside a table of the running processes. The package adds
a desktop entry, *Resource Monitor*: the `.desktop` file that lets the launcher open it in a
terminal.

## Flags

- `BTM_GENERATE=true` — An environment variable read by bottom's `build.rs`, the build script
  that cargo runs before it compiles the program. With it set, the script writes the manual page
  and the shell completions under `target/tmp/bottom/` while cargo builds. Without it the build
  script writes nothing. `build.sh` installs the manual page, `btm.1`, from there; the generated
  completions are not installed.

## Notes

The crates, the Rust libraries bottom depends on, come from the vendor bundle,
`bottom-vendor-<version>.tar.xz`, an archive that `ports/fetch` makes with `cargo vendor`.
`build.sh` unpacks it into the top of the source tree, where cargo finds its configuration. The
build then runs `--frozen --offline`, so cargo stays off the network (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

cargo installs no desktop entry, and upstream's `desktop/bottom.desktop` is left in the source
tree. The entry the package carries is the recipe's own. See
[Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port).
