## About
cargo-c builds a Rust library as a C library: a versioned shared library, a header and a pkg-config
file. `librsvg`, `libimagequant` and `libdovi` use its `cargo cbuild` and `cargo cinstall`.

## Flags
- `LIBSSH2_SYS_USE_PKG_CONFIG=1` — Link the system's libssh2, not the copy the crate carries.
- `LIBGIT2_NO_VENDOR=1` — Link the system's libgit2, or stop. `chroot.env` exports this only from
  `40_lang` on, and this port is in `31_compilers`.

## Notes
`cargo install` writes `.crates.toml` and `.crates2.json` into its root. `build.sh` deletes both.
