## About

Limine is the [boot loader]{.idx}, and the only one KDOS has. A boot loader is the program a
machine's firmware starts at power-on, and its job is to load the operating system's kernel. PCs
have one of two kinds of firmware, the older BIOS or UEFI. One build of Limine serves both: the
same menu and the same `limine.conf`, the file that describes the menu, start the system on a
BIOS machine and on a UEFI one. What a machine shows at power-on therefore does not depend on
how it started.

The port installs two things:

- Limine's boot files, in `/usr/share/limine`.
- The `limine` host program. It writes the BIOS boot code into a disk's first sector and, on a
  disk with a GPT partition table, Limine's stage into a BIOS boot partition (`limine
  bios-install <disk> [<partition number>]`; `kinstall` lays out partition 2 for it).

Two programs read `/usr/share/limine`. `script/phases/70_image/110_iso.sh` copies the boot files
onto the ISO and writes its menu. `kinstall`, the installer, copies them onto an installed
disk's EFI system partition. How the boot works on each firmware is in
[Limine and the kernel command line](../../../../docs/kdos/03-architecture/boot-and-init.md#limine-and-the-kernel-command-line),
and what the installer writes is in
[What the bootloader step writes](../../../../docs/kdos/04-programs/kinstall.md#what-the-bootloader-step-writes).

Limine is freestanding code: it runs under the firmware with no C library. Its configure script
uses `clang`, `ld.lld` and the `llvm-` binary tools for that code by default, whatever the host
compiler is, and assembles its BIOS and UEFI entry code with `nasm`. That is why
[clang](#port-clang), [llvm](#port-llvm), [lld](#port-lld) and [nasm](#port-nasm) are in
`depends`.

## Flags

- `--enable-bios` — Builds the BIOS port, which has two parts. `limine-bios.sys` is the second
  stage, which the BIOS boot code finds by name on a volume and loads. The boot code itself is
  compiled into the `limine` program for `limine bios-install` to write. The flag also turns on,
  by default, the BIOS CD image and the PXE image, `limine-bios-pxe.bin`, which is installed and
  which nothing in KDOS uses.
- `--enable-bios-cd` — Builds `limine-bios-cd.bin`, the El Torito image a BIOS boots the ISO
  from. El Torito is the standard for bootable CD images.
- `--enable-uefi-x86-64` — Builds `BOOTX64.EFI`, the loader 64-bit UEFI firmware runs.
- `--enable-uefi-ia32` — Builds `BOOTIA32.EFI`, the loader for 32-bit UEFI firmware on a 64-bit
  processor, as on early Atom tablets. The ISO and an installed disk carry it beside `BOOTX64.EFI`
  in `EFI/BOOT/`, and the firmware runs whichever of the two it can execute.
- `--enable-uefi-cd` — Builds `limine-uefi-cd.bin`, the UEFI El Torito image of the ISO. It is a
  small FAT image holding the EFI loaders that were built. configure needs `mcopy` to make it,
  which is why [mtools](#port-mtools) is in `depends`.

## Notes

The menu does not belong to this port. `110_iso.sh` writes the ISO's `limine.conf`, its font and
its wallpaper, and `kinstall` writes an installed disk's.

Leaving out a switch can stop the image phase. `110_iso.sh` copies `limine-bios.sys`,
`limine-bios-cd.bin`, `limine-uefi-cd.bin`, `BOOTX64.EFI` and `BOOTIA32.EFI` by name under
`set -e`, the shell setting that stops a script at the first command that fails. Every target is
off unless a switch turns it on. A build that drops one of the UEFI switches therefore leaves a
file missing from `/usr/share/limine`, and the image phase stops.

The two BIOS switches cover for each other. configure turns the CD image on by default when the
BIOS port is on, and turns the BIOS port on when the CD image is asked for. Only dropping both
loses `limine-bios.sys` and `limine-bios-cd.bin`.
