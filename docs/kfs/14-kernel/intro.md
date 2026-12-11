# The kernel

<!-- kfs:phase 60_kernel -->
<!-- kfs:order configuring building installing -->

This part is for anyone who builds KDOS or rebuilds its kernel. The kernel is the program at the
centre of the system: it controls the hardware and runs every other program. The chapters here
explain how the kernel is configured, compiled and put where a machine boots it.

The build runs in stages called [phases](../17-appendices/glossary.md#phase). The kernel phase,
`60_kernel`, builds the Linux kernel and its modules for the target root from KDOS's own
configuration. The target root is `build/fs`, the directory tree the build fills with the system.
A module is a part of the kernel, such as a driver, that is kept in its own file and loaded when
it is needed.

The phase installs two [ports](../17-appendices/glossary.md#port). A port is one piece of
software as the tree describes it.

1. [dwarves](#port-dwarves) comes first. It provides the `pahole` tool, which turns the kernel's
   debug information into [BTF]{.idx} (BPF Type Format, the kernel's description of its own data
   types).
2. [linux](#port-linux) is the kernel itself.

`60_kernel` is the last phase that builds ports. `70_image` follows and packs the tree into the
installation [medium](../../kdos/06-reference/glossary.md#medium).

The kernel's [recipe](../17-appendices/glossary.md#recipe), the set of build files for the port,
has more to it than a package page can hold. Three chapters explain it before the package pages:

- [Configuring the kernel](configuring.md) covers `kdos.config`, the file that holds KDOS's
  kernel configuration. It explains how the build resolves that file, how it refuses a
  configuration that came out different, and which options the rest of KDOS needs.
- [Building the kernel](building.md) covers the compile: the pinned build identity, the
  module-signing key, the panic-screen logo and what Rust and BTF need.
- [Installing the kernel](installing.md) follows the port's `postinstall.sh`, the hook script
  that runs once the port's files are installed, from the module index to the
  [ESP](../../kdos/06-reference/glossary.md#esp), the EFI system partition the machine boots
  from.

The package pages come after those three chapters. They are grouped into chapters by
[shelf]{.idx}, the subject directory a port is filed under, and the chapters follow the shelves'
own order. Within a shelf, the pages are in the order
[`kpkgdepends`](../../kdos/06-reference/glossary.md#kpkgdepends), the tool that works out
install order, builds them. Each port has a page or, when it has nothing unusual about it, a
compact card.

## See also

- [Reading a package page](../00-front/reading-a-package-page.md): how the package pages in this part are laid out
- [The build system](../../kdos/05-developer/build-system.md): what a phase is, and the list of packages each one installs
- [The kernel phase](../../kdos/05-developer/how-kdos-is-built.md#the-kernel-60_kernel): where this phase sits in the whole build, and how to change `kdos.config`

<!-- book-nav -->
---

*Part XIV. The kernel.* Previous: [Part XIII. The desktop](../13-desktop/intro.md) · [Contents](../README.md) · Next: [358. Configuring the kernel](configuring.md)
