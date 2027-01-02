## About
ublksrv serves [ublk]{.idx} devices: disks that a program provides and not the kernel. `ublk add -t loop`
makes one from a file, and other targets use NBD, NFS or NVMe. It needs the kernel's `ublk_drv`
module.

## Flags
- `-fpermissive` — g++ refuses some of the code otherwise.
- `--with-libnfs` — The NFS target.
- `--without-gnutls` — The NBD target has no TLS.
- `--without-libiscsi` — No iSCSI target.
- `noinst_PROGRAMS=` — Builds no demonstration programs.

## Patches
- `musl-prctl.patch` — Drops `<linux/prctl.h>`, which redefines what musl's `<sys/prctl.h>` has.

## Notes
`--with-libnfs` does not stop the build without a multithreaded [libnfs](#port-libnfs): `ublk.nfs` is
dropped. Look for it after a bump.
