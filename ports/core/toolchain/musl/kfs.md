## About
The C library and the dynamic linker, in one file. This port replaces the musl that the
[bootstrap](../../../../docs/kfs/03-bootstrap/020-musl-libc.md) cross-compiled. Why KDOS uses it is in
[musl as the host C library](../../../../docs/kdos/01-philosophy/decisions.md#musl-as-the-host-c-library).

## Flags
- `--enable-optimize` — Compile the string, memory and internal sources at `-O3`. The default does this only
  when `CFLAGS` names no level, and the tree's names `-O2`.

## Notes
- `tz-reload.patch` makes `tzset()` read a replaced zone file again. Without it the panel clock and every running
  program keep the old zone until they restart.
- That patch leaves the old zone file mapped on purpose: `tm_zone` in a filled `struct tm` still points into it.
- `ldconfig` is a script that does nothing. musl keeps no library cache, but makefiles call the command.
- Every program names `/lib/ld-musl-x86_64.so.1` as its interpreter. Never move it.
- The tree links with `-z pack-relative-relocs`, which musl reads from 1.2.4 on. Do not go below that; see
  [The release flags](../../../../docs/kdos/05-developer/writing-ports.md#the-release-flags).
