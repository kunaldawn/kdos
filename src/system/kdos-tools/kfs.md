## About
`kdos-tools` is one program with many names: `kdos`, `ksvc`, `service`, `kdos-getty`, `kdos-bootctl`
and [the rest](../../../docs/kdos/04-programs/README.md#ksvc--12-names). It is installed once, as
`/usr/sbin/ksvc`, and the other names are links to it.

## Flags
- `"$LIBS"/libkbuild/kb_json.c` — The JSON reader alone, which `kdos privacy` needs. The rest of libkbuild belongs to the build.
- `"$LIBS"/libksig/monocypher/*.c` — The code that checks signatures. It is the `BSD-2-Clause OR CC0-1.0` of the licence line.

## Notes
**A new name is two edits**: the table in `main.c`, and the link in `build.sh`.

**Link no new library.** The initramfs carries this whole program as `kdos-bootctl`. So `bus.c` opens
libbasu with `dlopen`, and `windows.c` speaks KWin's window protocol itself. It must not bind a version
above 21, whose opcodes it does not know.

**`depends` is mostly programs it runs.** Plasma's, such as `spectacle`, are built later and cannot be
there. A command must say so when one is missing.

**It is built in `42_graphics`** because kbd needs libxkbcommon.

**Only `firmware.h` decides which package a firmware file belongs to**, or `kdos hardware` and
`kdos firmware sync` would disagree.

**`image.c` makes a delta file by file.** `zstd --patch-from` looks back 2 GiB at most, and a slot is
larger.

**Run `secdb/vendor.py`, with a network, when `linux` moves to another series.** Otherwise `kdos cve`
calls the kernel unknown. `--corrections` applies `corrections.txt` alone.
