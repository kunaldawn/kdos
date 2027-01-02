# What the bootstrap leaves

`build/fs` now holds a small Linux userland with a compiler. You could enter it as a
[chroot](../17-appendices/glossary.md#chroot) and compile a program there.

## What is in the tree

| Area | Steps | What they give |
|---|---|---|
| Layout | [File system](000-file-system.md) | The directories, the links into `/usr`, and KDOS's own files from `fs/` |
| C library | [Linux headers](010-linux-headers.md), [musl](020-musl-libc.md) | The kernel's headers, `libc.so` and the dynamic linker |
| C++ and terminals | [libstdc++](030-libstdcxx.md), [ncurses](040-ncurses.md) | The libraries that GCC, readline and bash need |
| Unpacking | [xz](050-xz.md), [gzip](060-gzip.md), [tar](061-tar.md) | What opens a source archive |
| Command line | [coreutils](062-coreutils.md), [diffutils](063-diffutils.md), [findutils](064-findutils.md), [gawk](065-gawk.md), [grep](066-grep.md), [patch](067-patch.md), [sed](068-sed.md) | The tools every `build.sh` and configure script runs |
| Shell | [readline](070-readline.md), [bash](080-bash.md) | `bash`, and `sh` as a link to it |
| Toolchain | [binutils](090-binutils.md), [GCC](100-gcc.md), [make](110-make.md) | A native assembler, linker and C and C++ compiler |
| KDOS's own | [kpkg](120-kpkg.md), [kinstall](130-kinstall.md) | The package manager and the installer |

`build/cross` still holds the cross toolchain, which nothing inside the chroot uses.
`build/mark/bootstrap/` holds the [marks](intro.md#marks-and-kdos_replay) of the finished steps. A
[snapshot](../../kdos/05-developer/build-system.md#snapshots) of this phase saves these two with
`build/fs`.

## What is not there yet

- **No package owns anything.** kpkg is there but has installed nothing, so there is no
  package database.
- **The tools have almost no optional features.** There is no `grep -P`, no `gawk -M`, and no support
  for ACLs or extended attributes. Messages are in English only.
- **Only kpkg and kinstall have hardening flags of their own.** The rest has what GCC turns on by
  default, position-independent programs and stack protection. It is built without
  [`fortify-headers`]{.idx}, whose checks stop a program that overruns a buffer.
- **Most build tools are missing:** zlib, m4, Perl, Python, `pkg-config`, the autotools, CMake, Meson and
  gettext.
- **It does not boot.** It has no init, kernel or boot loader.

## Why `20_selfhost` builds it again

The next phase builds the toolchain a second time, for two reasons.

**Ownership.** kpkg [adopts](../../kdos/03-architecture/packaging.md#who-owns-a-file) a path that no
package claims. Each port therefore turns the files a step left into files of a package, which can be
checked, updated and removed. `30_foundation` does the same for the rest of the command line. In
`41_system`, [kdos-kpkg](#port-kdos-kpkg), [kdos-installer](#port-kdos-installer) and
[kdos-base-files](#port-kdos-base-files) take over KDOS's own files.

**[Self-hosting]{.idx}.** The container's compiler is behind everything in this tree. After
`20_selfhost`, the C library and the compiler have themselves been compiled on KDOS.

## See also

- [Entering the chroot](../04-chroot/entering.md): how the next phase runs inside this tree
- [Part V](../05-selfhost/intro.md): the self-hosting phase

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 30.* Previous: [29. kinstall](130-kinstall.md) · [Contents](../README.md) · Next: [Part IV. The chroot and kpkg](../04-chroot/intro.md)
