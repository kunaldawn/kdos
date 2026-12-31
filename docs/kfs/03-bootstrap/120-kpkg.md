# kpkg

kpkg is KDOS's package manager. It reads a [port](../17-appendices/glossary.md#port)'s
[recipe](../17-appendices/glossary.md#recipe), runs its `build.sh`, packs the result and installs
it, keeping a record of every file.

This step puts kpkg into `build/fs`, the root file system the build is filling. It has to happen
here because, from `20_selfhost` on, every package the build installs goes through a `kpkg install`
run inside `build/fs`. kpkg must be in the root before the first of them.

The first kpkg cannot be built as a port, because building a port needs kpkg. So `120_kpkg.sh` compiles it by
hand. It uses the cross compiler (the compiler of the
[cross toolchain](../17-appendices/glossary.md#cross-toolchain)), works straight from the tree's
own C sources, and installs the program into `build/fs` under its five names.

**Source:** `src/system/kdos-kpkg` and `src/libs` in this repository\
**Installs into:** `build/fs/usr/bin` and `build/fs/etc`\
**Approximate build time:** 0.2 SBU

The [SBU](../17-appendices/glossary.md#sbu) is the unit this book gives build times in.

## What it is built from

kpkg is the program in `src/system/kdos-kpkg` and three of KDOS's own libraries from `src/libs`:

- `libkbase`, the shared base: files, strings, processes, SHA-256;
- `libkpkg`, the configuration, the package database, the ports tree, the solver and the recipe
  hashes;
- `libksig`, Ed25519 signing and verification for the binary repository. It carries its
  cryptography as vendored source, a copy of another project's code kept in this repository, in
  `libksig/monocypher/`.

SHA-256 is a checksum: a short fingerprint computed from data, which changes when the data changes.
Ed25519 is a digital signature scheme: a way to sign data with a private key so that anyone holding
the matching public key can check the data has not changed since.

None of the four links anything but the C library. That is what lets kpkg be built here, against
[musl](../../kdos/06-reference/glossary.md#musl) and the kernel headers alone. That rule, and what
breaks if a library ever needs a real `-l`, is
[the constraint](../../kdos/05-developer/c-libraries.md#the-constraint) of KDOS's C libraries.

kpkg does run bash to execute a recipe's `build.sh`. That is a need of each build at run time, not
of the link.

## Installation of kpkg

The step names its sources and its output, a scratch file under `build/tmp`:

<!-- kfs:include script/phases/10_bootstrap/120_kpkg.sh lines=30-32 pin=57e6fce25b98 -->

### The mark is a hash

A mark is a file a step writes when it finishes. The other package steps of the bootstrap skip
themselves when their mark file exists.

This step writes a SHA-256 into its mark instead. The hash covers every `.c` and `.h` file and
[`kpkg.conf`]{.idx} in the four source directories, and the step script itself. The step skips only
when the stored hash still matches and `KDOS_REPLAY` is not `1` (see
[Marks](intro.md#marks-and-kdos_replay)):

<!-- kfs:include script/phases/10_bootstrap/120_kpkg.sh lines=39-47 pin=06f2d23891ca -->

The reason is that this copy is not built from a recipe, so no [recipe hash]{.idx} covers it. (A [recipe hash](../17-appendices/glossary.md#recipe-hash) is what tells the build to
rebuild a port whose files changed.) Without this hash a tree whose kpkg predates a change to its
sources would go on installing packages with the old logic up to `41_system`, which builds kpkg
again as a package.

The script is in the sum because its compile line sets the binary's flags.

### The compile line

The whole program is one compiler invocation. The libraries are not archives to link. They are
source files compiled into the program alongside its own.

<!-- kfs:include script/phases/10_bootstrap/120_kpkg.sh lines=49-56 pin=85f50342e902 -->

The line does not use the `CFLAGS` or `LDFLAGS` of `script/env/host.env`. Every flag kpkg is built
with is here. Because no later phase rebuilds kpkg, the line carries the tree's hardening itself.
Hardening flags make a program harder to exploit when it has a memory bug.

`-O2 -pipe`
: Optimise, and pass data between the compiler's stages through pipes rather than temporary files.

`-std=gnu11 -D_GNU_SOURCE`
: The C dialect the libraries are written in, with musl's GNU and Linux extensions declared.

`-Wall -Wextra`
: The full set of ordinary warnings.

`-fstack-protector-strong`
: A canary in every function with a local array or a local whose address is taken, checked before
  the function returns. A canary is a known value placed on the stack; if it has changed, something
  wrote past the end of a local variable.

`-fstack-clash-protection`
: A large stack allocation touches each page as it grows, so it cannot step over the guard page
  into other memory. The guard page is an unusable page of memory at the end of the stack; touching
  it stops the program.

`-Wl,-O1,--as-needed`
: The linker optimises its output. It records a shared library as needed only when the program
  uses it, which here is musl alone.

`-Wl,-z,now`
: Every symbol is bound when the program starts rather than at its first call, so the table of
  resolved addresses can be read-only for the whole of the program's life.

`-Wl,-z,pack-relative-relocs`
: Relative relocations are stored in the compact `DT_RELR` form, which musl's loader reads. A
  relocation is an address inside the program that the loader fills in when the program starts; the
  loader is the part of the C library that prepares a program to run.

`-Wl,--build-id=sha1`
: The binary carries a build ID note, a SHA-1 of its contents, so the same sources give the same
  ID. The cross compiler adds no build ID of its own.

`-I…`
: Each library's directory and the program's own, for their headers.

`-o "$OUT"`
: Write to `build/tmp/kdos-kpkg`. The source list is every `.c` file of the program, the three
  libraries and Monocypher, by glob.

### Installing it under five names

The last part of the step installs the binary, its four other names and its configuration file,
then writes the mark:

<!-- kfs:include script/phases/10_bootstrap/120_kpkg.sh lines=58-68 pin=e13f4113c9ea -->

`install -Dm755` puts the binary at `/usr/bin/kpkg`. kpkg is one program answering to five names,
and it decides what to do from the name it was run as. The loop therefore makes `kpkgadd`,
`kpkgbuild`, `kpkgdel` and `kpkgdepends` symbolic links to it. A symbolic link is a file that
points at another file. What each name does is in
[kpkg](../../kdos/03-architecture/packaging.md#kpkg).

`kpkg.conf` is copied to [`/etc/kpkg.conf`]{.idx}. It sets:

- where kpkg finds ports (`PORT_REPO`, the recipe tree at `/ports/core` and the `src/` areas under
  `/ports/src`);
- where it keeps sources, packages and its working directory, under `/var/cache/kpkg`;
- where the package database lives, `/var/lib/kpkg/db`.

The last line writes the source hash into the mark.

## Contents of kpkg

**Installed programs:** kpkg, kpkgadd, kpkgbuild, kpkgdel and kpkgdepends (the last four symbolic
links to kpkg)

**Installed file:** `/etc/kpkg.conf`

## Built again later

`41_system` builds the same sources as the [kdos-kpkg](#port-kdos-kpkg) package. The package adopts
`/usr/bin/kpkg` and its four links, so the kpkg on a finished image is the package's, and an update
can replace it. `/etc/kpkg.conf` stays this step's in a build. The package carries it as a default
for machines it updates.

A change to kpkg or to one of its three libraries needs both: this step runs again through the
mark's hash, and `41_system` rebuilds the package.
[Rebuilding one thing](../../kdos/05-developer/developing.md#rebuilding-one-thing) gives the
command line.

[Anatomy of a kpkg install](../04-chroot/kpkg-install.md) follows what this program does with its
first recipe.

## See also

- [Make](110-make.md), the step before this one, and [kinstall](130-kinstall.md), the step after it
- [Packaging](../../kdos/03-architecture/packaging.md): kpkg's commands, packages, ownership and the
  recipe hash
- [libkpkg](../../kdos/05-developer/c-libraries.md#libkpkg) and
  [libksig](../../kdos/05-developer/c-libraries.md#libksig): two of the three libraries kpkg is built on

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 28.* Previous: [27. Make](110-make.md) · [Contents](../README.md) · Next: [29. kinstall](130-kinstall.md)
