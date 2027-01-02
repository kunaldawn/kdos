## About
`pcscd`, which owns the smart card readers, and the library that [opensc](#port-opensc), GnuPG and
[libfido2](#port-libfido2) reach it with. [ccid](#port-ccid) is its USB driver.

## Flags
- `-Dlibsystemd=false` — meson takes this option as on when it is not set.

## Notes
- The build installs systemd units and a `sysusers.d` file all the same, so `build.sh` deletes them.
  `postinstall.sh` makes the `pcscd` account instead.
- `47_pcscd` must start after `polkitd`. Every client is authorised through polkit, so a `pcscd`
  started first refuses them all.
- `/etc/default/pcscd` is `fs/`'s file, not upstream's.
