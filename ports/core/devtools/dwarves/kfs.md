## About

dwarves is [pahole]{.idx} and the other tools that read DWARF debugging information: `pfunct`,
`pdwtags`, `codiff`, `ctracer`, `btfdiff` and the rest. DWARF is the format in which a compiler
records a program's types, functions and source lines for debuggers.

KDOS builds dwarves for the kernel. The [linux](#port-linux) port's configuration turns on
`CONFIG_DEBUG_INFO_BTF`, and with it `CONFIG_DEBUG_INFO_BTF_MODULES`, which defaults on. kbuild,
the kernel's build system, then runs `pahole` over the kernel's DWARF to produce BTF. BTF is the
compact description of the kernel's own types that [bpftrace](#port-bpftrace), `sched_ext` and
CO-RE BPF programs read. `linux` is the only port that depends on dwarves, and `60_kernel` builds
it just before the kernel.

Without `pahole` in the root, the kernel's `olddefconfig` drops BTF without a word. The kernel
recipe checks for that afterwards and stops the build; see
[The kernel configuration](../../../../docs/kdos/05-developer/how-kdos-is-built.md#the-kernel-configuration).

## Flags

- `-DLIBBPF_EMBEDDED=OFF` — Link the [libbpf](#port-libbpf) port, found through pkg-config, the
  tool that tells a build where an installed library is. Upstream's default is to compile the copy
  of libbpf the tarball carries in `lib/bpf`. With the switch, CMake stops if pkg-config finds no
  `libbpf` new enough.
- `-DLIB_INSTALL_DIR=lib` — Puts the libraries in `/usr/lib` with the rest. `CMakeLists.txt`
  installs `libdwarves`, `libdwarves_emit` and `libdwarves_reorganize` to `${LIB_INSTALL_DIR}`, a
  variable it never sets. `CMAKE_INSTALL_LIBDIR`, the usual CMake setting for the library
  directory, does not reach those two install lines.
- `-DCMAKE_DISABLE_FIND_PACKAGE_Python3=ON` — Stop CMake looking for Python. When it finds one,
  the build installs `ostra-cg`, a Python script that draws call graphs from a `ctracer` trace, and
  its module under `/usr/share/dwarves/runtime/python`. With the switch neither is installed. What
  the package holds then does not depend on whether `python3` happens to be in the root when it is
  built.

## Notes

- **musl has neither argp nor obstack**, the two glibc interfaces the tools are written against.
  musl is the C library KDOS uses, and glibc is the GNU C library.
  [argp-standalone](#port-argp-standalone) and [musl-obstack](#port-musl-obstack) provide the two
  interfaces as libraries. dwarves' own `Findargp.cmake` and `Findobstack.cmake` look for `libargp`
  and `libobstack`. When one finds nothing it prints `Assuming argp is in libc` (or `obstack`) and
  carries on. A root without the two ports therefore passes configure and fails to compile at the
  first `#include <argp.h>`.
