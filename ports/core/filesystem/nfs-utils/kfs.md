## About

nfs-utils mounts and serves NFS shares. The port writes two boot services, `63_gssd` and `72_nfsd`.
Each skips itself until a Kerberos keytab or a share in `/etc/exports` exists. `mount.nfs` is
setuid, so a user can mount a share that `fstab` lists.

## Flags

- `-Wno-error=format` — Undoes configure's `-Werror=format=2`.
- `--enable-nfsv4server` — Builds `nfsv4.exportd`, which the service runs in place of `rpc.mountd`.
- `--enable-ldap` — The LDAP name mapping; named, a missing library is an error.
- `--with-rpcgen=internal` — Otherwise configure stops without a system `rpcgen`.
- `--disable-sbin-override` — Keeps the mount helpers out of `/sbin`, which is a link on KDOS.

## Notes

- **`-include libgen.h` and `-D_LARGEFILE64_SOURCE` are needed on musl.** `nfsdctl.c` calls
  `basename()` and the internal `rpcgen` calls `stat64()` without declaring them.
- `build.sh` deletes the internal `rpcgen`, whose path [rpcsvc-proto](#port-rpcsvc-proto) owns, and
  `/var/lib/nfs/state`, which the daemons write.
- The server is NFSv4 only (`-N 3 -V 4`), so no portmapper or lock daemon starts.
- In `72_nfsd`, stop the threads before withdrawing the exports.
- `nfsv4.exportd` does not link at `-O0`.
