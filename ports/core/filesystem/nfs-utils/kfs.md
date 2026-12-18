## About
NFS, the Network File System, lets one machine use a directory that another machine shares over
the network. nfs-utils is the user-space half of NFS, the programs that run outside the kernel:

- for the client, `mount.nfs`, the helper that `mount -t nfs` runs;
- for the server, `exportfs`, `rpc.nfsd` and the daemons that serve exports (shared directories)
  from the kernel's NFS server;
- for both sides, the pieces that map user names to numeric IDs and that handle Kerberos, a
  network login system.

Where samba is how KDOS talks to Windows machines and phones, NFS is how it shares files with
another Unix machine with POSIX ownership, symbolic links and byte-range locks intact. The server
is NFSv4 only.

The recipe writes two boot services, `63_gssd` and `72_nfsd`. Each one skips itself until it has
something to do: `63_gssd` waits for a Kerberos keytab (the file that holds the machine's Kerberos
keys), and `72_nfsd` for a share in `/etc/exports`. See
[Services](../../../../docs/kdos/02-user-guide/administration.md#services).

`mount.nfs` is setuid, which means it runs with the rights of the file's owner and not those of
the person who starts it, so an ordinary user can mount a share listed in `fstab`.

## Flags
- `-D_LARGEFILE64_SOURCE` — Exposes musl's `stat64` and the other `*64` names; musl is the C
  library the build compiles against. The internal `rpcgen` this build compiles calls `stat64()`
  on `struct stat64`, which musl declares only under this macro.
- `-include libgen.h` — Includes `<libgen.h>` ahead of every source file. `nfsdctl.c` calls
  `basename()` without that header, and musl declares `basename` only there. Upstream builds with
  `-Werror=implicit-function-declaration`, which makes a call to an undeclared function an error,
  so the call stops the build.
- `-include stddef.h` — Includes `<stddef.h>` ahead of every source file, so `size_t`, `NULL` and
  `offsetof` are declared in every file, whichever headers it includes.
- `-Wno-error=format` — Turns format-string errors back into warnings, so they are printed and
  the build carries on. Upstream's configure adds `-Werror=format=2` to every compile.
- `--enable-nfsv4` — NFSv4 support, with `rpc.idmapd` and `nfsidmap` for mapping names to IDs.
  Upstream's default.
- `--enable-nfsv4server` — Builds `nfsv4.exportd`, the export daemon of an NFSv4-only server,
  which `72_nfsd` supervises in place of `rpc.mountd`. Off by upstream's default.
- `--enable-gss` — Builds `rpc.gssd`, the client side of RPCSEC_GSS, the security layer that
  carries Kerberos over NFS's remote calls. A `sec=krb5` mount needs it. It is linked against
  [krb5](#port-krb5). Upstream's default.
- `--disable-svcgss` — Does not build `rpc.svcgssd`, the server side of RPCSEC_GSS. Off is
  upstream's default.
- `--enable-ipv6` — IPv6 transport for the client and server. Upstream's default.
- `--enable-caps` — Links [libcap](#port-libcap) into `rpc.statd`, `sm-notify`, `nfsdcld` and
  `nfsref`. They use it to drop capabilities, the separate pieces of root's power, that they do
  not need. Named, the switch makes missing libcap headers a configure error.
- `--enable-uuid` — Uses libblkid, from [util-linux](#port-util-linux), to find an exported
  filesystem's UUID (its unique identifier) for the export cache. It also skips the version check
  that would otherwise turn the feature off for an old libblkid.
- `--enable-ldap` — Builds the `umich_ldap` ID-mapping plugin for libnfsidmap, against
  [openldap](#port-openldap). Named, the switch makes a missing LDAP library a configure error
  instead of a silent omission.
- `--without-systemd` — Installs no systemd units; KDOS has no systemd. Off is also upstream's
  default.
- `--with-statedir=/var/lib/nfs` — The state directory, where `rpc_pipefs` is mounted and
  `nfsdcld` keeps its client records. This is upstream's default, and both boot services mount
  `rpc_pipefs` under the same path.
- `--with-rpcgen=internal` — Generates the RPC stubs with the `rpcgen` in nfs-utils' own `tools/`
  directory instead of a system one. Without the flag, configure looks for `rpcgen` in
  `/usr/local/bin`, `/usr/bin` and `/bin` and stops when it finds none. The recipe does not
  depend on [rpcsvc-proto](#port-rpcsvc-proto), which provides it.
- `--disable-sbin-override` — Installs `mount.nfs` and the other mount helpers into `--sbindir`
  (`/usr/sbin`) rather than forcing them into `/sbin`. On KDOS `/sbin` is a symbolic link to
  `usr/sbin`, and a package carrying a real `/sbin` would collide with it. The
  `test ! -e "$PKG/sbin"` line checks that none was written.

## Notes
`make install` installs more than the package should carry, so the recipe deletes these files:

- The internal `rpcgen` and its manual page. [rpcsvc-proto](#port-rpcsvc-proto) owns
  `/usr/bin/rpcgen`, and kpkg refuses a path another package owns.
- `nfs.systemd.7`, a manual page about the systemd units. It is installed with or without them.
- `/var/lib/nfs/state`, the empty file `make install` creates for the NSM state number.
  `rpc.statd` and `sm-notify` write that file themselves when it is missing, and in the package
  it would be a file kpkg owns that the daemons rewrite.

`72_nfsd` starts the server with `rpc.nfsd -N 3 -V 4`. NFSv3 is off, so no portmapper,
`rpc.mountd`, `rpc.statd` or lock daemon is started, although the build installs them. Before
that command, the service does these things:

- It loads the `nfsd` kernel module and mounts the `nfsd` and `rpc_pipefs` filesystems.
- It supervises `nfsdcld` and `nfsv4.exportd`. Both run in the foreground (`-F`, `-f`) so the
  supervisor can restart them.
- It runs `exportfs -r`.

Stopping the service stops the threads first, so no request arrives for an export that is being
withdrawn.

`nfsv4.exportd` links only with optimisation on. `exportd.c` defines a C99 `inline` function with
no external definition, which is an undefined reference at `-O0`.

`autoreconf -f -i` regenerates the release's `configure` and `Makefile.in` with the tree's
autotools before configuring.
