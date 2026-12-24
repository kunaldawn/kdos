## About
dust shows what is filling a disk. It prints a tree of the largest directories under a path, each
with a bar for its share of the whole, sorted so the biggest entries sit next to the prompt. It
answers the question `du -sh * | sort -h` asks, in one command. The interactive shell aliases it
as `dud` (`/etc/bash.bashrc`), so typing `dud` runs it.

The recipe writes a terminal desktop entry for dust with `NoDisplay=true`, the key that keeps an
entry out of application menus. dust prints its report and exits, so a Start row, an entry in the
application menu, would open a terminal that closes at once.

## Notes
The build has no network, so the Rust crates dust builds against come from the vendor bundle,
`dust-vendor-<version>.tar.xz`. `ports/fetch` writes it with `cargo vendor` and pins it with its
own `sha256 =` line in the recipe. `build.sh` unpacks the bundle at the top of the tree, and cargo
builds `--frozen --offline` from it (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

`build.sh` sets `RUSTFLAGS="-C target-feature=-crt-static"` before the build. Rust's musl target
links statically unless told otherwise, and the flag makes dust link dynamically. Preflight fails
any recipe that runs `cargo build` without it.

The manual page and the bash, fish and zsh completions are upstream's pre-generated files in
`man-page/` and `completions/`. `build.sh` installs them as they are.
