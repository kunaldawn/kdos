## About
The makefiles that every NetSurf library builds with, [libcss](#port-libcss) and
[libdom](#port-libdom) among them. It holds no program.

## Flags
- `PREFIX=/usr` — The Makefile's own is `/opt/netsurf`.

## Notes
A NetSurf library finds the files through `NSSHARED=/usr/share/netsurf-buildsystem`, which its
recipe exports.

A plain `make` only prints usage.
