## About

ncdu browses what fills a disk, in the terminal. It is written in Zig.

## Flags

- `unset PKG_CONFIG_PATH` — Zig stops with `error: ReadFailure` when `pkg-config --list-all` prints
  over 400 KiB, and the tree's path lists each package three times.
- `-Dcpu=baseline` — Zig would otherwise build for the build machine's processor.
- `-Dpie=true`, `-Doptimize=ReleaseFast` — Zig's defaults are no PIE, and a debug build.

## Notes

The two Zig packages that `build.zig` names are sources. Their directory names in `build.sh` are
Zig's hashes, so a new version changes them.
