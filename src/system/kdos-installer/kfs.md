## About

kdos-installer is [kinstall]{.idx}, the installer. It is two things in one binary:

- the full-screen terminal wizard that copies the running live system onto a disk and makes it
  bootable;
- the headless backend the graphical installer ([kdos-installer-gui](#port-kdos-installer-gui))
  runs through pkexec with `--unattended --events json`.

It is written in C and links no library beyond musl, not even a terminal library. The work itself
— the probe, the answers, the install steps, the files that make the machine a KDOS Plasma desktop
and the event stream — is `kinstall-core` in `src/system/kinstall-core`, which uses `libkbase` and
`libkcolor` alone. This port's own sources are the wizard, drawn with `libktui`. All of it is
compiled from source into the binary, together with `kdos-appbox`'s `catalogue.c`, so the
installer reads the application catalogue itself instead of calling a program that may not exist
yet. Its pages, steps, answer files and event stream are in
[kinstall](../../../docs/kdos/04-programs/kinstall.md).

`41_system` builds this port, the last name in its `src-system.txt`, and the image and the
binhost carry its package. `10_bootstrap`'s `130_kinstall.sh` compiles the same sources first with
the cross compiler, so that every tree from the first bootable one onward has an installer, and
installs `/usr/bin/kinstall` as a file no package owns; this package adopts it (see
[Who owns a file](../../../docs/kdos/03-architecture/packaging.md#who-owns-a-file)).

## Notes

- **The two builds must compile the same sources.** Both take every `.c` file in this directory
  and in `kinstall-core` by glob, never by name, plus `appbox/catalogue.c`, so a file added on one
  side is on the other. Only the compiler flags differ: the port takes the tree's `CFLAGS` and
  `LDFLAGS`, and the bootstrap step writes its hardening flags out itself. See
  [How it is built](../../../docs/kdos/04-programs/kinstall.md#how-it-is-built).
- **kinstall-core is compiled without `libktui` on its include path** and archived as
  `libkinstall-core.a` before the wizard links it, so a `ktui.h` include or a `libktui` call in the
  backend fails this build, not only `testing/selftest.sh`, which links the backend alone too.
- **`kinstall-core` and `appbox/` are links, and the recipe hash follows them.** `kinstall-core`
  points at `../kinstall-core`, and `appbox/` holds links to `kdos-appbox`'s `catalogue.c` and its
  header `kdos-appbox.h`, so an edit to the backend or the catalogue reader rebuilds this port like
  an edit to its own sources. `catalogue.c` sits one directory down because both builds glob this
  directory's `*.c` for the wizard, and a link beside them would compile it twice. `CORE` and
  `APPBOX` in `build.sh` name the links, never the directories they point at, or the build would
  read files the hash does not cover.
- **`-I"$APPBOX"` is for `catalogue.c`'s header**, the one header of `kdos-appbox` it needs;
  nothing else of that program is compiled in.
- **`sysvinit` is a dependency** for `reboot`, which the installer runs at the end of an install
  that asks for it.
- **A library added to its compile line must be compiled from source.** One that needs a real
  `-l` cannot be cross-compiled in the bootstrap, so the bootstrap step would have to move to a
  package phase, and every tree before that phase would lose its installer.
