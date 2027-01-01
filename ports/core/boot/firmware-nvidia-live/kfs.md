## About

firmware-nvidia-live is the part of [firmware-nvidia](#port-firmware-nvidia) that the installation
medium has room for. Firmware is code that a device driver loads into the hardware it drives.
`nouveau`, the kernel's driver for NVIDIA graphics, accelerates nothing on a GeForce GTX 950 or
newer without it, and brings up no display through a Turing or later card's own hardware.

The port installs a second copy of the files into `/lib/firmware/updates`, which the kernel
searches before `/lib/firmware`. It holds:

| Cards | Files | Bytes |
|---|---|---|
| GeForce GTX 950 to 1080, Titan V (`gm20x`, `gp10x`, `gv100`) | The signed firmware, whole | 249,459 |
| GTX 16 and RTX 20 (`tu10x`, `tu11x`) | The signed firmware, and version 570.144 of the GSP firmware | 14,507,370 |
| RTX 30 and RTX 40 (`ga10x`, `ad10x`) | The signed firmware, and version 535.113.01 of the GSP firmware | 26,970,964 |

GSP is the processor inside those cards that runs NVIDIA's firmware. That is 399 files and links,
41,727,793 bytes, against the 109,123,593 of the whole.

An RTX 50 (`gb20x`) is not covered. `nouveau` runs it with 570.144 alone, whose image for the RTX
30 and later is 51,749,496 bytes at `zstd`'s highest level.

## Notes

**Why the RTX 30 and 40 get the older version.** `nouveau` asks for 570.144 first and for
535.113.01 when the first is absent. The older image is 26,285,961 bytes compressed and the newer
51,762,663. With firmware-nvidia installed the kernel finds 570.144 in `/lib/firmware`, and
`nouveau` takes it. The boot log of a machine without it shows a failed load of the newer
version before the older one loads.

**Why a second copy.** A file moved out of firmware-nvidia would be lost on a machine that
updates in place, because a package's upgrade deletes the files it no longer ships and nothing
there installs the port that took them; see the rule in the
[linux-firmware](#port-linux-firmware) note. Under `updates/` the two packages share no path, so
either installs and leaves without the other.

**It is the first thing to leave.** Every other firmware port on the medium is a machine's
network, storage or sound. Without this one a machine still draws, in software. Take it out of
`ports/base` when the image outgrows `KDOS_ISO_MAX`.

The script is the shared `build.sh` of the set. Its `fw_live` function names the files. A bump of
linux-firmware that brings a new GSP version, or a kernel whose `nouveau` asks for another, needs
that list changed: compare it with `modinfo -F firmware nouveau`.

## Flags

- `--zstd` — Compresses every `File:` entry of `WHENCE`, upstream's list of the files, as
  `copy-firmware.sh` copies it. See [linux-firmware](#port-linux-firmware), whose note describes
  the build every port of the set shares.
