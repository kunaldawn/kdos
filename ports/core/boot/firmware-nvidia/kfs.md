## About

firmware-nvidia is NVIDIA's share of [linux-firmware](#port-linux-firmware), the collection of
files that device drivers load into the hardware they drive. It holds everything under `nvidia/`.
`nouveau`, the kernel's open-source driver for NVIDIA graphics, needs two kinds of file from it:

- the signed firmware, to accelerate a GPU from second-generation Maxwell (GM20x) on;
- the GSP firmware, to initialise a Turing or later GPU at all.

The port installs 507 files and links, 109,123,593 bytes, and is not on the installation medium. The
medium carries [firmware-nvidia-live](#port-firmware-nvidia-live) instead, a part of these files
that covers the GeForce GTX 950 to the RTX 40. An RTX 50 draws with the software renderer until
`kdos firmware sync` has installed this port. `kdos doctor` warns when `nouveau` is bound to a
device and neither port is there.

## Flags

- `--zstd` — Compresses every `File:` entry of `WHENCE`, upstream's list of the files, as
  `copy-firmware.sh` copies it. The kernel decompresses each file as it loads it. See
  [linux-firmware](#port-linux-firmware), whose note describes the build every port of the set
  shares.
