## About

kdos-installer is [kinstall]{.idx}, the installer: the program that puts KDOS on a disk. It is
two things in one binary:

- the full-screen terminal wizard that copies the running live system onto a disk and makes it
  bootable;
- the headless backend, which has no screen of its own. The graphical installer
  ([kdos-installer-gui](#port-kdos-installer-gui)) runs it through pkexec with
  `--unattended --events json`.

It is written in C and links no library beyond musl, the C library KDOS uses, not even a terminal
library. Everything it uses is compiled from source into the one binary. Beside the three KDOS
libraries named below, the sources come from three places:

- `kinstall-core` in `src/system/kinstall-core` is the work itself: the probe, the answers, the
  partition table beside another system, the install steps, the repair of an installed system, the
  files that make the machine a KDOS Plasma desktop and the event stream. It uses `libkbase` and
  `libkcolor` alone.
- This port's own sources are the wizard, drawn with `libktui`.
- `kdos-appbox`'s `catalogue.c` lets the installer read the application catalogue itself instead
  of calling a program that may not exist yet.

Its pages, steps, answer files and event stream are in
[kinstall](../../../docs/kdos/04-programs/kinstall.md).

The installer is built twice. `41_system` builds this port, the last name in its
`src-system.txt`, and the image and the binhost carry its package. Before that, `10_bootstrap`'s
`130_kinstall.sh` compiles the same sources with the cross compiler, so that every tree from the
first bootable one onward has an installer. That step installs `/usr/bin/kinstall` as a file no
package owns, and this package adopts it (see
[Who owns a file](../../../docs/kdos/03-architecture/packaging.md#who-owns-a-file)).

## Notes

- **The Welcome page's HARDWARE list runs `kdos hardware`** and reads its text. `kdos` is found on
  `PATH` when the page is first drawn and is not in `depends`: without it, or when it fails, the
  list is left out and the install is unchanged.
- **The two builds must compile the same sources.** Both take every `.c` file in this directory
  and in `kinstall-core` by glob, a pattern such as `*.c`, never by name, plus
  `appbox/catalogue.c`. A file added on one side is therefore on the other. Only the compiler
  flags differ: the port takes the tree's `CFLAGS` and `LDFLAGS`, and the bootstrap step writes
  its hardening flags out itself. See
  [How it is built](../../../docs/kdos/04-programs/kinstall.md#how-it-is-built).
- **kinstall-core is compiled without `libktui` on its include path** and archived as
  `libkinstall-core.a` before the wizard links it. A `ktui.h` include or a `libktui` call in the
  backend therefore fails this build. It also fails `testing/selftest.sh`, which links the
  backend alone too.
- **`kinstall-core` and `appbox/` are links, and the recipe hash follows them.** The
  [recipe hash](../../../docs/kfs/17-appendices/glossary.md#recipe-hash) is the fingerprint the
  build uses to tell whether a port has changed. `kinstall-core` points at `../kinstall-core`,
  and `appbox/` holds links to `kdos-appbox`'s `catalogue.c` and its header `kdos-appbox.h`. An
  edit to the backend or the catalogue reader therefore rebuilds this port like an edit to its
  own sources. `catalogue.c` sits one directory down because both builds glob this directory's
  `*.c` for the wizard, and a link beside them would compile it twice. `CORE` and `APPBOX` in
  `build.sh` name the links, never the directories they point at. Naming the directories would
  make the build read files the hash does not cover.
- **`-I"$APPBOX"` is for `catalogue.c`'s header**, the one header of `kdos-appbox` it needs;
  nothing else of that program is compiled in.
- **`sysvinit` is a dependency** for `reboot`, which the installer runs at the end of an install
  that asks for it.
- **A library added to its compile line must be compiled from source.** One that needs a real
  `-l`, the flag that links an already built library, cannot be cross-compiled in the bootstrap.
  The bootstrap step would then have to move to a package phase, and every tree before that phase
  would lose its installer.
