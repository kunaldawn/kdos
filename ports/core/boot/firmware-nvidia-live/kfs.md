## About

This is the part of [firmware-nvidia](#port-firmware-nvidia) that fits on the installation medium:
GeForce GTX 950 to RTX 40, for `nouveau`. Without it these cards have no acceleration. An RTX 50 needs
the full port, whose file for it is too large.

## Notes

- **It installs a second copy, under `/lib/firmware/updates`**, which the kernel searches first. The
  two packages share no path, so either can come and go. Do not move files out of firmware-nvidia
  instead: an update in place would delete them.
- **RTX 30 and 40 get the older GSP firmware, 535.113.01**, at half the size of 570.144. `nouveau`
  asks for the newer one first, so the boot log shows one failed load. With firmware-nvidia installed
  it uses the newer.
- **Check `fw_live` in `build.sh` at every bump** of the firmware or the kernel. Compare its GSP
  versions with `modinfo -F firmware nouveau`.
- **It is the first port to drop** from `ports/base` when the image outgrows `KDOS_ISO_MAX`. Without it
  a machine still draws, in software.
- **`build.sh` is shared by the whole set**, byte for byte; see [linux-firmware](#port-linux-firmware).
