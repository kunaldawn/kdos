# The kernel

<!-- kfs:phase 60_kernel -->
<!-- kfs:order configuring building installing -->

The [phase](../17-appendices/glossary.md#phase) `60_kernel` builds the Linux kernel and its modules
from KDOS's own configuration. It installs two [ports](../17-appendices/glossary.md#port):

1. [dwarves](#port-dwarves), for the `pahole` program. It turns the kernel's debug information into
   [BTF]{.idx}, the kernel's description of its own data types.
2. [linux](#port-linux), the kernel itself.

No port is built after them. The next phase, `70_image`, makes the installation medium.

The kernel's recipe needs more room than a package page has, so three chapters explain it first:

- [Configuring the kernel](configuring.md): `kdos.config`, the checks on it, and the options the
  rest of KDOS needs.
- [Building the kernel](building.md): the compile, the module-signing key and the panic-screen logo.
- [Installing the kernel](installing.md): the hook that indexes the modules, builds an initramfs and
  copies both to the [ESP](../../kdos/06-reference/glossary.md#esp).

The package pages follow.

## See also

- [Reading a package page](../00-front/reading-a-package-page.md): how the package pages are laid out
- [The kernel phase](../../kdos/05-developer/how-kdos-is-built.md#the-kernel-60_kernel): where this phase sits in the build, and how to change `kdos.config`

<!-- book-nav -->
---

*Part XIV. The kernel.* Previous: [Part XIII. The desktop](../13-desktop/intro.md) · [Contents](../README.md) · Next: [361. Configuring the kernel](configuring.md)
