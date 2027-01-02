## About

[QEMU]{.idx} emulates a whole machine, so that another operating system runs on this one, at full
speed with KVM. [libvirt](#port-libvirt) and KDOS's test rig run it.

## Flags

- `--target-list=x86_64-softmmu,aarch64-softmmu,riscv64-softmmu` — three machines; each adds much to
  the package.
- `--enable-fdt=system` — the tarball has no copy of [dtc](#port-dtc).
- `--disable-containers` — configure otherwise plans to build firmware in a podman image.
- `--disable-install-blobs` — no prebuilt firmware; `build.sh` compiles it from `roms/`.
- `--disable-docs` — needs a Sphinx theme that is not a port.
- `--disable-malloc-trim` — musl has no `malloc_trim()`.

## Patches

- `ipxe-arch-i386.patch` — Sets the code size before each `.arch i386` line, which GNU as 2.41 otherwise refuses in iPXE's 64-bit build.
- `edk2-gcc-no-werror.patch` — Adds `-Wno-error` to edk2's compiler flags. Apply it before `efirom`, which copies them.

## Notes

- Keep `--disable-download`. configure otherwise goes online for Python packages the tarball has.
- Build the firmware without the tree's `CFLAGS` and `LDFLAGS`, and with `-std=gnu11`: edk2 and iPXE
  are not valid C23.
- Keep `MAKEFLAGS` unset for edk2. An inherited `-j` breaks its build.
- Pad the aarch64 images to 64 MiB, or the `virt` machine refuses them.
- A missing network card ROM stops QEMU.
- OpenSBI needs its `O=` directory to exist, as an absolute path.
- meson links libX11 into the GTK window when GTK has X11, and no switch stops it. Keep
  [libX11](#port-libX11) in `depends`.
