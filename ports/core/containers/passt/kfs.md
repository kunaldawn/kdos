## About
passt and pasta connect a virtual machine or a container to the network without root. `pasta` is the
network of every rootless podman container; `passt` serves QEMU and libvirt guests. `pesto` changes
the port forwarding of a running one.

## Flags
- `VERSION="$version"` — Otherwise each program reports `unknown version`, for want of a git history.
- `prefix=/usr` — The makefile's default is `/usr/local`.

## Patches
- `musl-close-range.patch` — Includes passt's own `linux_dep.h` in `isolation.c`, because musl has no
  `close_range()`.

## Notes
- **The `fmt` put first on `PATH`** only copies its input. `seccomp.sh` prints a list through `fmt -t`,
  and a `fmt` that refuses `-t` would stop it with the seccomp header half written.
- **`passt.avx2` must stay beside `passt`**, which switches to it on a processor that has AVX2.
