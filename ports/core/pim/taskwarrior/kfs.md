## About

Taskwarrior is a to-do list for the command line: `task`. [taskwarrior-tui](#port-taskwarrior-tui)
is its interactive view. Its storage is a Rust crate, which CMake builds through
[corrosion](#port-corrosion).

## Flags

- `-DSYSTEM_CORROSION=ON` — use the port; otherwise CMake clones corrosion from GitHub.
- `-DINSTALLED_CXXBRIDGE` — the `cxxbridge` program built just before, from the vendor bundle.
- `--config` — takes the crates from the bundle; `cxxbridge-cmd` is built outside the source tree,
  where cargo does not find the bundle's own configuration.
- `LIBSQLITE3_SYS_USE_PKG_CONFIG=1` — link [sqlite](#port-sqlite), not a compiled copy.

## Notes

- corrosion takes an installed `cxxbridge` only when its version equals the `cxx` crate's. Otherwise
  it downloads one, and the build fails. So `build.sh` builds it with the source's own `Cargo.lock`;
  keep that on a bump.
- CMake reads `LIBSQLITE3_SYS_USE_PKG_CONFIG` too. Without it, `task` does not link, because the
  Rust half calls SQLite.
