## About

zoxide is a `cd`, the command that changes directory, with a memory. It remembers which
directories are used and how recently, and jumps to the best match for a few letters.

On KDOS the system `bash.bashrc` runs `zoxide init bash --cmd j`, so the jump command is `j` (see
[Shell environment](../../../../docs/kdos/06-reference/configuration.md#shell-environment)).

## Notes

zoxide is written in Rust. Its build tool is cargo, and the libraries it depends on are called
crates. The build has no network, so the crates come from the vendor bundle,
`zoxide-vendor-<version>.tar.xz`, made by `ports/fetch` with `cargo vendor`. `build.sh` unpacks it
into the top of the source tree, where cargo finds its configuration, and the build runs
`--frozen --offline` (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

cargo builds only the binary. `build.sh` therefore copies the manual pages and the bash, zsh and
fish completions from the source tree to the places each shell reads them.
