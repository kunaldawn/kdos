## About

liblxi finds and talks to LXI test instruments, such as oscilloscopes and power supplies, over the
network. [lxi-tools](#port-lxi-tools) uses it.

## Flags

- `-Db_lundef=true` — Refuses a library with unresolved symbols; upstream turns this off.

## Notes

- musl has no RPC, so the patch links [libtirpc](#port-libtirpc). Without the patch and the switch,
  `lxi` builds and then stops at load with `xdr_u_char: symbol not found`.
- The `grep` line stops the build when [avahi](#port-avahi) was not found. Discovery would otherwise
  find nothing.
