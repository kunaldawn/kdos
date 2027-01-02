## About

restic makes deduplicated, encrypted backups, on a disk or a remote server. `kdos backup`,
[kup](#port-kup) and [deja-dup](#port-deja-dup) use it. `restic mount` runs [fuse](#port-fuse)'s
`fusermount`, which is a run-time dependency.

## Notes

`restic generate` creates no directory, so `build.sh` makes all four first.
