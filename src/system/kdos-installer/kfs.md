## About
[kinstall]{.idx} puts KDOS on a disk. It is the terminal installer, and it does the work for
[kdos-installer-gui](#port-kdos-installer-gui); see [kinstall](../../../docs/kdos/04-programs/kinstall.md).

It is built twice. `10_bootstrap` cross-compiles it, so that every tree has an installer from the first
boot on. This port builds it again, and
[takes over the file](../../../docs/kdos/03-architecture/packaging.md#who-owns-a-file).

## Flags
- `-I"$APPBOX"` — For `catalogue.c`'s header. Nothing else of [kdos-appbox](#port-kdos-appbox) is compiled in.

## Notes
- **Both builds must compile the same files.** Each takes every `.c` file by pattern. Do not name files
  one by one.
- **Use `CORE` and `APPBOX` in `build.sh`, never the directories behind them.** They are links in this
  port, and the recipe hash follows only what is in the port. Otherwise an edit there would not rebuild
  it.
- **Keep the link to `catalogue.c` in `appbox/`.** Beside the other sources it would be compiled twice.
- **The code in `kinstall-core` must not use `libktui`.** It is compiled without it, and this build and
  `testing/selftest.sh` fail if it does.
- **A new library must be compiled from source.** One that needs `-l` cannot be cross-compiled, and the early
  trees would lose their installer.
- **`sysvinit` is in `depends` for `reboot`.** `kdos` is not in it: without `kdos hardware` the Welcome page
  leaves out its hardware list.
