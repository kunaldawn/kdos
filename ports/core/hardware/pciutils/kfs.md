## About

pciutils is `lspci`, `setpci` and `libpci`. [powertop](#port-powertop), [fastfetch](#port-fastfetch)
and the browsers use the library. The device names come from [hwdata](#port-hwdata).

## Flags

- `SHARED=yes` — Builds a shared library.
- `LIBKMOD=yes` — Like `ZLIB`, `DNS` and `HWDB`, named because the makefile drops a feature whose
  library it does not find.

## Notes

Give both `make` lines the same variables.

`build.sh` deletes the installed `pci.ids.gz`. `libpci` opens that file first, and would read
pciutils' old list instead of hwdata's `pci.ids`.
