## About
Keeps the shell history in a SQLite database and makes `Ctrl+R` a full-screen search over it. It is built
without sync, so the history stays on the machine. See
[Shell environment](../../../../docs/kdos/06-reference/configuration.md#shell-environment).

## Flags
- `--exclude=vendor/axoasset` — The bundle's copy has no checksum file, and cargo then refuses the whole
  bundle. The source tree has its own copy.
- `--config .kdos-vendor/.cargo/config.toml` — The source has a `vendor/` already, so the bundle goes in
  `.kdos-vendor`.
- `--no-default-features`, `--features client,clipboard,pty-proxy` — Leave out sync, the update check, the
  daemon and the AI features.

## Notes
The `readelf` lines fail the build if a crate compiled its own SQLite or zstd. `atuin-client` still
compiles its sync code, because other crates ask for it; no command here calls it.
