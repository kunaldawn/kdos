## About

Limine is KDOS's only [boot loader]{.idx}, for BIOS and UEFI machines. `110_iso.sh` and `kinstall`
copy its files from `/usr/share/limine` and write the menu.

## Flags

- `--enable-uefi-ia32` — Builds the loader for 32-bit UEFI firmware on a 64-bit processor.
- `--enable-uefi-cd` — Builds the ISO's UEFI boot image, which needs `mcopy` from
  [mtools](#port-mtools).

## Notes

Every target is off unless a switch turns it on. `110_iso.sh` copies `limine-bios.sys`,
`limine-bios-cd.bin`, `limine-uefi-cd.bin`, `BOOTX64.EFI` and `BOOTIA32.EFI` by name, so the image
phase stops when a UEFI switch is dropped. The two BIOS switches turn each other on; only dropping
both loses their files.
