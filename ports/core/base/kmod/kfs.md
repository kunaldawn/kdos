## About
kmod loads and unloads kernel modules. `modprobe`, `insmod`, `rmmod`, `lsmod`, `modinfo` and
`depmod` are links to one program, and [eudev](#port-eudev) uses its library, `libkmod`, to load
drivers.

## Flags
- `-include libgen.h` — Declare musl's `basename()`, which kmod then calls in place of its own.
- `--with-xz`, `--with-zstd`, `--with-zlib` — Read compressed modules. All are off by default, and
  the kernel's own are zstd.
- `--without-openssl` — `modinfo` then names no signer of a module. The kernel checks signatures by
  itself.

## Patches
- `relative-tool-links.patch` — Links the tools to `../bin/kmod` by a fixed relative target, where
  upstream computes one from `$(DESTDIR)`.

## Notes
configure stops without [scdoc](#port-scdoc), which builds the manual pages.

musl's `basename()` cuts trailing slashes off the string it is given, and kmod's own does not.
Adding or removing `-include libgen.h` changes which one every kmod program calls.
