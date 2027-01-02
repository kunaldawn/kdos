## About

KDiskFree lists the filesystems with their free space, and mounts the entries of `/etc/fstab`.

## Notes

The program reads `df -kT`, so it needs the `df` of [coreutils](#port-coreutils), which is in
`depends` for run time only. It mounts with `mount` and `umount` from
[util-linux](#port-util-linux); an ordinary user can mount only the entries marked `user`.
