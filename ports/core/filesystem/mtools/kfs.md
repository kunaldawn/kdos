## About

mtools reads and writes FAT filesystems without mounting them. [limine](#port-limine)'s configure
needs `mcopy` to make the ISO's UEFI boot image.

## Flags

- `--disable-floppyd` — configure would build this X11 daemon whenever it finds X.

## Notes

`make install` installs floppyd's two manual pages even without it, so `build.sh` deletes them.
