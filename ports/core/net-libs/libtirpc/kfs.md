## About
libtirpc is the transport-independent Sun RPC library. RPC, a remote procedure call, lets a
program call a function that runs in another program, often on another machine. Sun RPC is also
called ONC RPC. The library provides the client and server calls, XDR encoding (the format RPC
data takes on the wire), `rpcbind` registration and the `/etc/netconfig` transport table.

musl, the C library KDOS is built on, has no RPC code of its own. Every program here that speaks
ONC RPC links this library instead, among them [nfs-utils](#port-nfs-utils),
[samba](#port-samba), [libvirt](#port-libvirt) and [lsof](#port-lsof).

## Flags
- `--enable-gssapi` — Build RPCSEC_GSS, the Kerberos-authenticated RPC security flavour that
  NFS's `sec=krb5` mounts use. It is configure's default. Configure stops if `gssapi.h` or
  `krb5-config` is missing, so [krb5](#port-krb5) is in `depends`.
- `--enable-rpcdb` — Compile libtirpc's own `getrpcent()`, `getrpcbyname()` and
  `getrpcbynumber()` and export them from the library. These functions look RPC program names up
  in `/etc/rpc`. Upstream leaves them out by default, for a C library that has its own. musl's
  `<netdb.h>` declares none of them. `/etc/rpc` itself comes from [iana-etc](#port-iana-etc).
