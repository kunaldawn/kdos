# kinstall

kinstall is the KDOS [installer]{.idx}. The last step of the bootstrap compiles it by hand, as it does
[kpkg](120-kpkg.md), so that every tree from this phase on has an installer.

**Source:** `src/system/kdos-installer`, `src/system/kinstall-core`, `src/system/kdos-appbox/catalogue.c`, and `libkbase`, `libktui` and `libkcolor` in `src/libs`\
**Approximate build time:** 0.2 SBU

kinstall links only the C library. Everything else it needs is compiled in:

- the terminal wizard, from `src/system/kdos-installer`;
- the installer's core, from `src/system/kinstall-core`, which every front end shares;
- the reader of the application catalogue, from kdos-appbox;
- three of KDOS's libraries, `libktui` with the terminal interface among them.

Keep it so. A library that needs a real `-l` would move this build to a later phase, and no tree before
that phase would have an installer.

## Installation of kinstall

Name the sources and the output, then compile everything in one command:

<!-- kfs:include script/phases/10_bootstrap/130_kinstall.sh lines=36-40 pin=66ec9924c9e9 -->

<!-- kfs:include script/phases/10_bootstrap/130_kinstall.sh lines=57-66 pin=e591c5659022 -->

The flags are those of [kpkg's compile line](120-kpkg.md#the-compile-line).

Every `.c` file of the two source directories is compiled by pattern, never by name. The port beside
the sources builds the same program from the same directories. With a list of names, a new file could
be added to one and forgotten in the other.

`kinstall-core` and `appbox` are links inside the port's directory, so the port's
[recipe hash](../17-appendices/glossary.md#recipe-hash) covers what they point to.

Last, `install -Dm755` puts the program at `/usr/bin/kinstall`. The step's mark is an empty file, unlike
kpkg's. After a change to the installer, this copy is built again only when you
[name the step](intro.md#marks-and-kdos_replay). The image does not need it, because its copy comes from
the package.

## Contents of kinstall

**Installed program:** `kinstall`

## Built again later

`41_system` builds the [kdos-installer](#port-kdos-installer) port, and its package takes over
`/usr/bin/kinstall`. That is the installer on the image. The port compiles the core into a static
library first, the same sources the graphical installer
[kdos-installer-gui](#port-kdos-installer-gui) builds on, and uses the
[release flags](../../kdos/05-developer/writing-ports.md#the-release-flags).

## See also

- [kinstall](../../kdos/04-programs/kinstall.md): the installer's pages, steps and answer files
- [Rebuilding one thing](../../kdos/05-developer/developing.md#rebuilding-one-thing): the command after a change

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 29.* Previous: [28. kpkg](120-kpkg.md) · [Contents](../README.md) · Next: [30. What the bootstrap leaves](what-you-have.md)
