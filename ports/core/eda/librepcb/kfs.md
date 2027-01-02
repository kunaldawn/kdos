## About

LibrePCB draws schematics and lays out circuit boards from versioned libraries, and exports Gerber
and STEP. The interface is Qt 6, with parts in Slint and a Rust core.

## Flags

- `-DUNBUNDLE_POLYCLIPPING=ON` — Uses the [polyclipping](#port-polyclipping) port.

## Patches

- `offline-defaults.patch` — Turns off automatic library updates and live part lookups, which ask `api.librepcb.org` unprompted.

## Notes

- **Make the vendor bundle by hand at each bump.** `ports/fetch` cannot, because the source is a
  zip. Run `cargo vendor --sync libs/slint/Cargo.toml` in `libs/librepcb/rust-core`, as in
  [A bundle no tool writes](../../../../docs/kdos/05-developer/writing-ports.md#a-bundle-no-tool-writes).
  Then run `ports/publish librepcb`.
- The bundle goes into `$SRC_ROOT`: cargo resolves its vendor directory against the parent of
  `CARGO_HOME`.
- The lint warns of an `RPATH` in `liblibrepcbslint.so`. The vendored `qttypes` crate writes it, a
  vendored crate cannot be edited, and the directory is `/usr/lib`, so it does no harm.
