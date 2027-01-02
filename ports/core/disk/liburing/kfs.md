## About
liburing is the library for [io_uring]{.idx}, the kernel's asynchronous input and output. qemu, samba and
postgresql use it.

## Flags
- `--use-libc` — Otherwise it is built without the C library and the tree's hardening flags.
- `--mandir=/usr/share/man` — The default is `/usr/man`.

## Notes
- **Run `make` only after a configure that worked.** Without `config-host.mak` the makefile runs
  configure itself, with no options, and both flags above are lost.
- **There is no `--prefix`**: `/usr` is the default, and the switch runs `realpath -s`, which not every
  `realpath` accepts.
