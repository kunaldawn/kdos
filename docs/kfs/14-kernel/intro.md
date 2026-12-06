# The kernel

<!-- kfs:phase 60_kernel -->
<!-- kfs:order configuring building installing -->

This part is for anyone who builds KDOS or rebuilds its kernel. It explains how the kernel is
configured, compiled and put where a machine boots it.

The kernel phase, `60_kernel`, builds the Linux kernel and its modules for the target root from
KDOS's own configuration. It installs two ports: [dwarves](#port-dwarves), for the `pahole` tool
that turns the kernel's debug information into [BTF]{.idx} (BPF Type Format, the kernel's
description of its own data types), and then [linux](#port-linux) itself. It is the last phase
that builds ports; `70_image` follows and packs the tree into the installation
[medium](../../kdos/06-reference/glossary.md#medium).

The kernel's recipe has more to it than a package page can hold, so three chapters explain it
before the package pages:

- [Configuring the kernel](configuring.md) covers `kdos.config`, how the build resolves it and
  refuses a configuration that came out different, and the options the rest of KDOS needs.
- [Building the kernel](building.md) covers the compile: the pinned build identity, the
  module-signing key, the panic-screen logo and what Rust and BTF need.
- [Installing the kernel](installing.md) follows the port's `postinstall.sh` from the module
  index to the [ESP](../../kdos/06-reference/glossary.md#esp), the EFI system partition the
  machine boots from.

The package pages follow in chapters by [shelf]{.idx}, in the shelves' own order, and within a
shelf in the order [`kpkgdepends`](../../kdos/06-reference/glossary.md#kpkgdepends) builds them.
Each port has a page or, when it has nothing unusual about it, a compact card.

## See also

- [Reading a package page](../00-front/reading-a-package-page.md): how the pages below are laid out
- [The build system](../../kdos/05-developer/build-system.md): phases and their package lists
- [The kernel phase](../../kdos/05-developer/how-kdos-is-built.md#the-kernel-60_kernel): the phase in the whole build, and how to change `kdos.config`

<!-- book-nav -->
---

*Part XIV. The kernel.* Previous: [Part XIII. The desktop](../13-desktop/intro.md) · [Contents](../README.md) · Next: [358. Configuring the kernel](configuring.md)
