# kpkg

[kpkg](../17-appendices/glossary.md#kpkg) is KDOS's package manager. From `20_selfhost` on, every
package is installed by a `kpkg install` inside `build/fs`. Building a port needs kpkg, so the first
copy cannot be a port: `120_kpkg.sh` compiles it by hand with the cross compiler.

**Source:** `src/system/kdos-kpkg`, and `libkbase`, `libkpkg` and `libksig` in `src/libs`\
**Installs into:** `build/fs/usr/bin` and `build/fs/etc`\
**Approximate build time:** 0.2 SBU

None of these sources links anything but the C library, which is why they can be built this early (see
[the constraint](../../kdos/05-developer/c-libraries.md#the-constraint)).

## Installation of kpkg

Name the sources and the output:

<!-- kfs:include script/phases/10_bootstrap/120_kpkg.sh lines=30-32 pin=57e6fce25b98 -->

### The mark is a hash

Other steps leave an empty mark. This one writes a SHA-256 of kpkg's sources and of the script itself:

<!-- kfs:include script/phases/10_bootstrap/120_kpkg.sh lines=39-47 pin=06f2d23891ca -->

No [recipe hash]{.idx} covers this copy. Without the mark's hash, a tree would go on installing
packages with an old kpkg after its sources had changed.

### The compile line

The libraries are compiled in as source files, in one command:

<!-- kfs:include script/phases/10_bootstrap/120_kpkg.sh lines=49-56 pin=85f50342e902 -->

The line uses none of the flags of `script/env/host.env`. It carries its own hardening, because this
copy is the kpkg of every phase up to `41_system`.

`-std=gnu11 -D_GNU_SOURCE`
: The C standard the sources are written in, with musl's extensions.

`-fstack-protector-strong`, `-fstack-clash-protection`
: Stop the program when its stack has been overwritten or runs into other memory.

`-Wl,-O1,--as-needed,-z,now`
: Record only the libraries that are used, and bind every symbol at start.

`-Wl,-z,pack-relative-relocs`
: Store relocations in the compact form that musl reads.

`-Wl,--build-id=sha1`
: Add a build ID made from the contents, so the same sources give the same ID.

### Installing it under five names

kpkg is one program with five names, and [does a different job](../../kdos/03-architecture/packaging.md#kpkg)
under each:

<!-- kfs:include script/phases/10_bootstrap/120_kpkg.sh lines=58-68 pin=e13f4113c9ea -->

The script also installs [`/etc/kpkg.conf`]{.idx}, from [`kpkg.conf`]{.idx}. It names the directories
of the recipes, the sources, the packages and the package database.

## Contents of kpkg

**Installed programs:** `kpkg`, and its links `kpkgadd`, `kpkgbuild`, `kpkgdel` and `kpkgdepends`

**Installed file:** `/etc/kpkg.conf`

## Built again later

`41_system` builds the same sources as the [kdos-kpkg](#port-kdos-kpkg) package. It takes over the
program and its links, so that an update can replace them.

A change to kpkg needs both: this step, which the hash runs again, and the package (see
[Rebuilding one thing](../../kdos/05-developer/developing.md#rebuilding-one-thing)).

## See also

- [Anatomy of a kpkg install](../04-chroot/kpkg-install.md): what this program does with a recipe
- [Packaging](../../kdos/03-architecture/packaging.md): packages, ownership and the recipe hash

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 28.* Previous: [27. Make](110-make.md) · [Contents](../README.md) · Next: [29. kinstall](130-kinstall.md)
