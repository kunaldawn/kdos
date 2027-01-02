# Linux API headers

The Linux API headers describe the kernel's interface to programs. [musl](020-musl-libc.md) is compiled
against them in the next step.

**Source:** the [linux](#port-linux) port\
**Approximate build time:** 0.2 SBU

## Installation of the Linux API headers

Unpack the kernel source and install its headers:

<!-- kfs:include script/phases/10_bootstrap/010_linux_headers.sh lines=23-27 pin=a801b2404770 -->

Nothing needs to be configured, and nothing is compiled for KDOS.

### The meaning of the make options

`ARCH=x86_64`
: Install the headers for 64-bit x86, whatever machine runs the build.

`headers_install`
: Install the headers meant for programs, without the parts only the kernel uses. It uses `rsync`,
  adds and overwrites files, and never deletes a header that is already there.

`INSTALL_HDR_PATH=$SYSROOT/usr`
: Write the headers to `build/fs/usr/include`.

## Contents

**Installed headers:** `/usr/include/{asm,asm-generic,cxl,drm,fwctl,linux,misc,mtd,rdma,regulator,scsi,sound,video,xen}/*.h`

## Built again later

The [linux](#port-linux) port, in `60_kernel`, installs the same headers into its package. From then
on that package owns them.

## See also

- [Part III](intro.md): the bootstrap, and what every step has in common

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 9.* Previous: [8. The file system](000-file-system.md) · [Contents](../README.md) · Next: [10. musl libc](020-musl-libc.md)
