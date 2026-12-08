# Linux API headers

The Linux API headers are the files that tell a C program how to talk to the Linux kernel. A
program in user space, which means any program that runs outside the kernel, asks the kernel for
things through system calls. The headers describe that interface:

- the system call numbers,
- the structures that calls such as `ioctl` and `stat` fill in,
- the constants of every subsystem.

You need them this early because [musl](../../kdos/06-reference/glossary.md#musl) is compiled
against them in the next step. musl is the C library, the code almost every program links to reach
the kernel. After that, every program that talks to a device or a socket includes them.

This step installs the headers from the kernel source of the [`linux`]{.idx} port into
`build/fs/usr/include`. A [port](../17-appendices/glossary.md#port) is one piece of software as the
tree describes it: a directory that holds its build instructions. This page shows the commands of
`script/phases/10_bootstrap/010_linux_headers.sh` and explains them.

**Source:** the archive of the [linux](#port-linux) port\
**Installs into:** `build/fs/usr/include`\
**Approximate build time:** 0.2 SBU

The build time is given in [SBU](../17-appendices/glossary.md#sbu), the unit this book uses for
build times.

## Installation of the Linux API headers

The step unpacks the kernel source of the `linux` port, changes into it and runs one `make`
command:

<!-- kfs:include script/phases/10_bootstrap/010_linux_headers.sh lines=23-27 pin=a801b2404770 -->

The whole kernel source is unpacked, although only its headers are installed. Nothing is
configured and nothing is compiled for the target, the system being built. The step builds only
two programs, both with the container's compiler:

- [`unifdef`]{.idx}, the helper that the header install runs;
- `fixdep`, the kernel build's own dependency tool.

### The meaning of the make options

`ARCH=x86_64`
: Install the headers of 64-bit x86, the `asm` directory among them, whatever the machine running
  the build is.

`headers_install`
: Install the user-space API headers. These are the `uapi` half of the kernel's headers. The
  `unifdef` helper strips out the parts that are only for the kernel's own use. The target then
  copies only the `.h` files to the destination with `rsync`, which the container provides. The
  copy adds and overwrites; it never deletes a header already there.

`INSTALL_HDR_PATH=$SYSROOT/usr`
: Write the headers to `build/fs/usr/include`. That gives you `linux`, `asm`, `asm-generic` and
  the directory of each subsystem that has one, such as `drm`, `sound` and `rdma`.

## Contents

**Installed headers:** `/usr/include/{asm,asm-generic,cxl,drm,fwctl,linux,misc,mtd,rdma,regulator,scsi,sound,video,xen}/*.h`,
with `asm` holding the x86 headers and the system call numbers generated for it.

## Built again later

This step is not the only place the headers are installed. The [linux](#port-linux) port, in
the `60_kernel` phase, builds the kernel itself. After that it runs the same target into its
package:
`make INSTALL_HDR_PATH=$PKG/usr headers_install`. The headers are the same files, written by the
same source.

Who owns the headers changes at that point:

- Until that phase installs the package, the headers in `build/fs/usr/include` belong to no
  package.
- Once it does, [kpkg](../17-appendices/glossary.md#kpkg), the KDOS package manager, adopts them
  as the `linux` package's files (see [Part III](intro.md#what-the-bootstrap-leaves-behind)).

The port builds natively inside the [chroot](../17-appendices/glossary.md#chroot), so it gives no
`ARCH`.

## See also

- [Part III](intro.md): the bootstrap
- [musl libc](020-musl-libc.md): the library compiled against these headers
- [How KDOS is built](../../kdos/05-developer/how-kdos-is-built.md#the-kernel-60_kernel): the kernel phase that builds the `linux` port

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 9.* Previous: [8. The file system](000-file-system.md) · [Contents](../README.md) · Next: [10. musl libc](020-musl-libc.md)
