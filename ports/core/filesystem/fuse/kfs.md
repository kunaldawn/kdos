## About

FUSE lets a program serve a filesystem. The port is libfuse 3 and `fusermount3`, the setuid helper
that mounts for a user. sshfs, [gocryptfs](#port-gocryptfs), gvfs, the document portal,
`rclone mount` and `restic mount` use it.

## Flags

- `-Dinitscriptdir=` — Empty: upstream's init script has a name `rcS` never runs.
- `-Dudevrulesdir=/lib/udev/rules.d` — Where the rule that opens `/dev/fuse` to everyone goes.

## Notes

- **io_uring drops out without an error** when [liburing](#port-liburing) or libnuma, from
  [numactl](#port-numactl), is missing, whatever `-Denable-io-uring` says. Both are in `depends`,
  and the `readelf` line stops such a build.
- `build.sh` deletes the `/dev/fuse` node that the install script creates in the package.
  `fusermount3` must stay setuid root.
- Keep the `fusermount` link: restic's FUSE client runs the old name.
