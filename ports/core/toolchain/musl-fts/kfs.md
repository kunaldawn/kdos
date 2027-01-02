## About
The `fts` functions, which walk a directory tree. glibc has them and musl does not.
[elfutils](#port-elfutils), [btrfs-progs](#port-btrfs-progs), [clamav](#port-clamav) and others link it.

## Notes
- The source is a tag archive with no `configure`, so `build.sh` runs `./bootstrap.sh` first.
- Upstream does not install `fts.3`; `build.sh` does. [man-pages](#port-man-pages) deletes its own copy, because
  two packages cannot own one path.
