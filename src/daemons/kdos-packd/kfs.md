## About

`kdos-packd` is the only program on a KDOS machine that mounts an application [pack]{.idx}. It
checks the signature first, builds a box's root from the packs, and installs and rolls them back for
[kdos-appbox](#port-kdos-appbox). See
[Packs and boxes](../../../docs/kdos/03-architecture/packs-and-boxes.md) and
[kdos-packd](../../../docs/kdos/04-programs/daemons.md#kdos-packd).

## Notes

Link nothing beyond KDOS's own libraries: whatever a root daemon links runs as root. `libksig` holds
the Monocypher code, which is why `license` names `BSD-2-Clause OR CC0-1.0` and `build.sh` installs
its licence file.

The daemon sets `/var/lib/kdos/packs/staging` to mode 01777 when it starts. Until it has run once,
only root can write there.

The kernel needs its `erofs` driver. Without it `/etc/init.d/59_packd.sh` skips the daemon and no
pack works.
