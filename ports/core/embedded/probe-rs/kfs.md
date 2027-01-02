## About

probe-rs flashes and debugs ARM, RISC-V and Xtensa chips through a debug probe, and shows what they
print over [RTT]{.idx}. The port installs `probe-rs`, `cargo-flash` and `cargo-embed`.

## Flags

- `-p probe-rs-tools` — the package that holds the three programs.

## Notes

- The descriptions of the chips are compiled in. For one that is missing, pass a file with
  `--chip-description-path`. They hold code for the chip, carried as upstream publishes it; see
  [What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source).
- A probe that `fs/etc/udev/rules.d/70-kdos-debug.rules` does not name opens only for root.
