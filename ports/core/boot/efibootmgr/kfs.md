## About

efibootmgr lists and changes the UEFI boot entries. `kinstall` runs it to write the `KDOS` entry,
and it is on every system so a person can repair an entry the firmware dropped.

## Flags

- `EFIDIR=kdos` — Names the directory under `\EFI\`; the Makefile refuses to build without it.
- `-Wno-address`, `-Wno-stringop-overflow` — Turn off two warnings that upstream's `-Werror` would
  make fatal.

## Notes

`-Wno-error` does not help here: upstream puts its `-Werror` after `$(CFLAGS)`, and the last one
wins. Name each new warning that stops the build.
