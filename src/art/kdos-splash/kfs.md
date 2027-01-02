## About
`kdos-splash` is the picture you see from the start of the initramfs until the login screen. It
draws on `/dev/fb0`, with no graphics library. What it draws and the commands it takes are in
[The splash](../../../docs/kdos/03-architecture/boot-and-init.md#the-splash).

## Flags
- `-static-pie` — The initramfs step copies the program without its libraries, so it must need none.
- `-I"$LIBS/libkcolor"` — For the accent table in `kcolor.h`, compiled in because no `/etc/kdos/accent` can be read in the initramfs.

## Notes
**One process draws the whole boot.** After `switch_root` every path it opens is in the emptied
initramfs, so open a file it needs later before that, or send it through its FIFO. The mounted
root's release comes that way: an installed machine keeps one initramfs across most updates.

**The font is decompressed here**, because the program reads a bare PSF file only. Without the font
it draws nothing.

**After `handoff`, do not blank on the first `EBUSY`.** That comes before the compositor's first
frame, and the screen would stay black until then. The comment above the hold has the rule.

**The tagline is held to a contrast of 4.52:1**, not 4.5, because libkcolor, which the self-test
judges with, rounds differently.

**To test on a development machine**, `KDOS_SPLASH_CMDLINE` names a file to read in place of the kernel
command line, and `KDOS_SPLASH_NEWROOT` the root whose release arrives in a `preview`.
