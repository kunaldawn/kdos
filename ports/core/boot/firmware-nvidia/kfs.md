## About

firmware-nvidia is NVIDIA's share of [linux-firmware](#port-linux-firmware), the collection of
files that device drivers load into the hardware they drive. It holds everything under `nvidia/`.
`nouveau`, the kernel's open-source driver for NVIDIA graphics, needs two kinds of file from it:

- the signed firmware, to accelerate a GPU from second-generation Maxwell (GM20x) on;
- the GSP firmware, to initialise a Turing or later GPU at all.

The port installs 507 files and links, 114,317,252 bytes. It is not on the installation medium.
A live session on such a GPU draws with the software renderer, and `kdos firmware sync` installs
this port. `kdos doctor` warns when `nouveau` is bound to a device without it.

## Flags

- `--zstd` — Compresses every `File:` entry of `WHENCE`, upstream's list of the files, as
  `copy-firmware.sh` copies it. The kernel decompresses each file as it loads it. See
  [linux-firmware](#port-linux-firmware), whose note describes the build every port of the set
  shares.
