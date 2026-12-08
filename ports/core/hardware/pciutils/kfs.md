## About

pciutils is a set of tools for looking at PCI devices. PCI is the bus that connects parts such as
graphics cards, network cards and storage controllers to the rest of the computer. The port
installs three things:

- `lspci`, which lists the PCI devices of the machine with their names, capabilities and the
  kernel driver bound to each;
- `setpci`, which reads and writes their configuration registers;
- `libpci`, the library under both.

A device reports itself only as numbers. The names come from the PCI ID list, `pci.ids`, which the
[hwdata](#port-hwdata) port installs. In KDOS the browsers, [powertop](#port-powertop),
[fastfetch](#port-fastfetch) and most of the other ports that list pciutils as a dependency use
`libpci`; [tlp](#port-tlp) runs `lspci`.

There is no `configure` script to choose features with. Every setting is a make variable, a
`NAME=value` pair given on the `make` command line. `build.sh` keeps them in the `pci_opts` array
and passes the array to both `make` lines, so the install step cannot configure a different library
from the one that was built. Left unset, each feature is auto-detected and quietly dropped when its
library is missing, so every one is named here.

## Flags

- `SHAREDIR=/usr/share/hwdata` — The directory where the tools look for `pci.ids`. It is set to
  `/usr/share/hwdata` because that is where hwdata installs the list.
- `SHARED=yes` — Build `libpci` as a shared library, one that programs load when they start; the
  makefile's default is a static one, which is copied into each program instead. `install-lib` on
  the install line then installs it with its headers and pkg-config file, the file that tells
  other builds how to compile and link against the library.
- `ZLIB=yes` — Read the ID list through zlib, a compression library, so a compressed `pci.ids.gz`
  is read as well as a plain `pci.ids`.
- `DNS=yes` — Build `lspci -q`. That option looks up a device missing from the local ID list in
  the central PCI ID database over DNS, and caches the answer in `$XDG_CACHE_HOME/pci-ids`, or in
  `~/.cache/pci-ids` when that variable is unset. `lspci` reaches the network only when that option
  is given.
- `LIBKMOD=yes` — Link [kmod](#port-kmod)'s `libkmod`, so `lspci -k` names the kernel modules able
  to drive each device. Because the value is `yes` and not left to auto-detection, a `libkmod` that
  pkg-config cannot find stops the build.
- `HWDB=yes` — When the ID list has no name for a device, look it up in udev's hardware database,
  which [eudev](#port-eudev) builds.
- `OPT` — The compile flags the makefile uses. `build.sh` gives it the tree's `CFLAGS` with
  `-fPIC -DPIC` added, which the shared library needs.

## Notes

With `ZLIB=yes` the library's default ID file is `pci.ids.gz`, and `make install` installs a copy
of the list under that name. `build.sh` deletes that copy. When the `.gz` file does not exist,
`libpci` drops the suffix and opens `pci.ids`. Every program therefore reads hwdata's list, and not
the copy in pciutils' own tarball.

The makefile installs `libpci.so.<version>` with mode 644, which leaves the file without its
execute permission. `build.sh` sets it to 755.
