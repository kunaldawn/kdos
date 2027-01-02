## About

libnbd is a client for the Network Block Device protocol, by which one program uses a disk that
another serves. [libvirt](#port-libvirt) and [nbdkit](#port-nbdkit) link it. Its tools are `nbdsh`,
`nbdcopy`, `nbdinfo`, `nbdfuse` and `nbdublk`.

## Flags

- `--enable-python` — the Python module, which `nbdsh` needs.
- `--enable-ublk` — `nbdublk`, which makes a block device of a served disk, with
  [ubdsrv](#port-ubdsrv) and [liburing](#port-liburing).
- `--disable-ocaml`, `--disable-golang`, `--disable-rust` — no port uses these bindings.
- `--with-bash-completions` — stop without [bash-completion](#port-bash-completion), instead of
  leaving them out.

## Patches

- `musl-unistd.patch` — Includes `<unistd.h>` in `ublk/tgt.c`, which calls `gettid()` and `getpid()`; on musl no other header brings it in.

## Notes

Without `ublksrv`, configure only warns and leaves `nbdublk` out. `build.sh` checks that it was
installed.
