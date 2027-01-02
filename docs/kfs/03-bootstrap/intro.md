# The bootstrap

<!-- kfs:phase 10_bootstrap -->

The [bootstrap]{.idx} uses the cross compiler to fill `build/fs` with the smallest system that can
compile the rest of KDOS by itself: the Linux headers, [musl]{.idx}, [libstdc++]{.idx}, the GNU
command line, bash, a native binutils and GCC, make, and last
[kpkg](../17-appendices/glossary.md#kpkg) and the installer.

Each of the twenty-two scripts has a chapter here, in the order they run. The phase takes about 20
[SBU](../17-appendices/glossary.md#sbu), and more than half of that is the native GCC. When it ends,
the build enters `build/fs` as a [chroot](../17-appendices/glossary.md#chroot), and kpkg builds every
later package from a [recipe](../17-appendices/glossary.md#recipe).

## The bootstrap and Linux From Scratch

If you know Linux From Scratch, this is the plan of its chapters 5 and 6: a cross toolchain, the
headers and C library, temporary tools, then the chroot. Four things differ:

- **The C library is musl**, and its `libc.so` is also the dynamic linker. There is no `ld-linux`
  to set up. The small file of that name on a KDOS system only says that a glibc program needs a
  [box](../17-appendices/glossary.md#box).
- **There is no m4 and no `file`**, and readline is a step of its own, because bash links it.
- **kpkg and kinstall are built here.** From `20_selfhost` on, nothing is built by hand.
- **The cross toolchain stays outside the root**, in `build/cross`, so nothing has to be cleaned out.

Almost nothing built here lasts. `20_selfhost` and `30_foundation` build the tools again as ports,
`60_kernel` takes over the kernel headers, and `41_system` packages kpkg and the installer.

## The shape of a step

Every package step has the same frame. `066_grep.sh` is a plain one, shown whole:

<!-- kfs:include script/phases/10_bootstrap/066_grep.sh -->

`phase.env` loads the [environment of Part II](../02-cross/intro.md#the-environment) and sets `MARK`
to `build/mark/bootstrap`. The `if` skips a step that is [already done](#marks-and-kdos_replay).
The switches that most steps share are:

`--host=$KDOS_TARGET`
: Build programs that run on KDOS, with the `x86_64-kdos-linux-musl-` tools.

`--build=$(build-aux/config.guess)`
: Name the machine the build runs on. Configure then knows that it is cross-compiling, and runs no
  program it has compiled.

`--prefix=/usr` and `make DESTDIR=$SYSROOT install`
: Install into `build/fs/usr`, and compile `/usr` into the programs as the place of their files.

`--disable-nls`
: Build no translated messages. kpkg removes them from the later package, so a copy installed here
  would stay for good with no owner.

Steps 050, 070, 080, 090, 100 and 110 give no `--build`. Configure then finds out by running a test
program. In `050_xz.sh`, `070_readline.sh`, `080_bash.sh` and `110_make.sh` that program runs, since
the container has musl too, and the log says `checking whether we are cross compiling... no`. The
result is still compiled and linked by the cross toolchain.

## Marks and KDOS_REPLAY

A finished step leaves an empty file, its mark, in `build/mark/bootstrap/`, and a step that finds its
mark exits at once (see
[Guards in the early phases](../../kdos/05-developer/build-system.md#guards-in-the-early-phases)). Two
steps differ. `000_file_system.sh` has no mark and runs every time.
`120_kpkg.sh` keeps a hash of kpkg's sources in its mark, and runs again when they change.

To run a step in spite of its mark, name it in a build plan. kdosbuild then sets `KDOS_REPLAY=1` for
it:

```sh
make build BUILD_ARGS="--phases 10_bootstrap --steps 10_bootstrap:062_coreutils.sh"
```

Do this only on a tree that has not gone past `10_bootstrap`. On a later tree the step overwrites the
port's files without telling kpkg, and what fails next looks like an ordinary build error (see
[Re-running an early phase on a later tree](../../kdos/05-developer/build-troubleshooting.md#re-running-an-early-phase-on-a-later-tree)).
`000_file_system.sh` is the exception: it is [safe on any tree](000-file-system.md#running-it-on-its-own).

`080_bash.sh` and `100_gcc.sh` stop at their `ln` line when the link exists. Delete
`build/fs/usr/bin/sh` or `build/fs/usr/bin/cc` before you run one of them again.

## How a step finds its source

`script/lib/port.sh` does the part of kpkg's work that the bootstrap needs:

`port_dir NAME`
: Print the port's directory, `ports/core/<shelf>/NAME`. It is an error when no shelf or more than
  one shelf has the name.

`extract_port_source NAME`
: Unpack the port's archive into `build/tmp` and print `build/tmp/$name-$version`. The archive must
  unpack to a directory of that name.

`get_port_version NAME`
: Print the recipe's `version`.

The functions read a recipe line by line and expand its variables. A backtick or `$(` in one of the
recipe's own helper variables runs as a command, so do not write one.

The archive is the first one named by a `source =` line that is in the port's directory, where
`make fetch` put it. The first source is stored as `$name-$version` with its extension. `Source tarball not found` means that the tree has not been fetched (see
[Sources and the archive](../01-preparing/sources.md)). `extract_port_source` checks no hash, because
`make fetch` did. It applies no patch and never reads the port's `build.sh`.

## What the bootstrap leaves behind

No package owns the files installed here. When a later phase installs a port over them, kpkg
[adopts](../../kdos/03-architecture/packaging.md#who-owns-a-file) the paths that the port has too. A
file the port does not install would stay, unowned, for good.

The steps therefore delete what their port leaves out, such as the libtool archives (`.la`),
findutils' `locate` and the HTML manuals. The image phase
[removes](../15-image/020-cleanup.md#unowned-documentation-and-catalogues) any unowned manual or
translation that is left, and [stops](../15-image/087-gates.md#the-six-checks) on any it finds after
that.

## See also

- [What the bootstrap leaves](what-you-have.md): the tree at the end of the phase
- [A minimal KDOS](../../kdos/05-developer/how-kdos-is-built.md#a-minimal-kdos-10_bootstrap): the phase in the whole build

<!-- book-nav -->
---

*Part III. The bootstrap.* Previous: [7. Cross GCC, pass 1](../02-cross/gcc.md) · [Contents](../README.md) · Next: [8. The file system](000-file-system.md)
