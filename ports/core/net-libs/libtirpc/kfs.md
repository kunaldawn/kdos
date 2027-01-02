## About

libtirpc is the Sun RPC library. musl has no RPC code, so [nfs-utils](#port-nfs-utils),
[samba](#port-samba), [libvirt](#port-libvirt) and [lsof](#port-lsof) link this.

## Flags

- `--enable-rpcdb` — build `getrpcent()` and its relatives, which read `/etc/rpc`; musl has none of
  them.
