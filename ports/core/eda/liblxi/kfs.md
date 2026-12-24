## About
liblxi is a library for talking to LXI test instruments, such as oscilloscopes, power supplies
and signal generators. LXI is a standard for controlling instruments over a network. The library
speaks to them over the VXI-11 RPC protocol and raw TCP, and finds them on the network with mDNS
through [avahi](#port-avahi). [lxi-tools](#port-lxi-tools) is its one consumer: the `lxi` command
and the `lxi-gui` window.

## Flags
- `-Db_lundef=true` — Link the library with `--no-undefined`, so the linker refuses a library
  that calls a function nothing provides. Upstream's `meson.build` sets `b_lundef=false` in its
  default options, which lets a library with unresolved symbols link and fail only when a
  program loads it. With the switch a missing library stops the build.

## Notes
VXI-11 is Sun RPC, a way for a program to call functions on another machine. musl carries no RPC,
so every `xdr_*` and `clnt_*` call resolves in [libtirpc](#port-libtirpc). `link-tirpc.patch` adds
libtirpc to the library's dependencies on every system that uses it; upstream adds it only on
Cygwin.

Without the patch the `xdr_*` and `clnt_*` calls are left unresolved. What happens next depends
on the flag:

- With `-Db_lundef=true` the library's link stops on them.
- Without that switch `liblxi.so.1` links with no `libtirpc.so.3` in `NEEDED`, its list of the
  libraries to load with it, and `lxi` stops at load with `xdr_u_char: symbol not found`.

The `grep` after setup stops the build when configure did not find `avahi-client/client.h`. In
that case `src/meson.build` compiles no mDNS backend, and mDNS discovery finds nothing.
