## About
An x86 assembler. [veracrypt](#port-veracrypt) is the one port that needs it; the rest use
[nasm](#port-nasm).

## Flags
- `ac_cv_header_stdc=yes` — configure stops without this answer, and the tree's autoconf no longer sets it.
- `--enable-python` — Python writes the instruction tables, which the tag archive lacks.
- `XMLTO=:` — Install the manual pages as they come, not made again.

## Notes
Upstream has made no release since 1.3.0, and its open advisories are not patched. They need hostile assembly
source, and yasm reads only what a port ships.
