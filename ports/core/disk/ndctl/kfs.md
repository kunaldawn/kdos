## About
ndctl manages persistent memory, with `daxctl` for direct access to it and `cxl` for memory on a CXL link.
[libblockdev](#port-libblockdev) links its library.

## Flags
- `-Dversion-tag=$version` — Otherwise a script asks git.
- `-Dbashcompletiondir=/usr/share/bash-completion/completions` — Otherwise meson asks bash-completion's own file.

## Patches
- `strerror.patch` — Calls `strerror()`, because musl's `strerror_r()` returns a number and not the message.
