## About
iamb is a Matrix chat client for the terminal, driven with vim's keys. It has rooms, threads,
encryption and image previews.

## Notes
The desktop entry is `NoDisplay=true`, because iamb exits until `~/.config/iamb/config.toml` names
an account.

The `readelf` check stops a build in which a crate compiled its own SQLite. Keep it.

AWS-LC is compiled in, and has no switch for a system copy. A bump that moves `aws-lc-sys` changes
its row in `src/system/kdos-tools/secdb/bundled.txt`; see
[Bundled copies](../../../../docs/kdos/03-architecture/packaging.md#bundled-copies).
