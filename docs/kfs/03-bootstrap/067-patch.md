# Patch

GNU patch takes a diff, a file that lists the changes between two versions of some text, and
applies those changes to a tree of files. KDOS needs it early because a
[port](../17-appendices/glossary.md#port) can carry patches for its upstream source, and the
port's `build.sh` applies them itself. From `20_selfhost` on, that `build.sh` runs inside
`build/fs`, the bootstrap root this phase fills, where the only tools are the ones the root
holds. So the root has to hold patch.

`067_patch.sh` cross-compiles patch: it builds the program in the build container with the
[cross toolchain](../17-appendices/glossary.md#cross-toolchain), which produces programs for KDOS.
It uses the same source tarball as the [patch](#port-patch) port and installs the result into
`build/fs`.

**Source:** the archive of the [patch](#port-patch) port\
**Installs into:** `build/fs/usr`\
**Approximate build time:** 0.2 SBU

## Installation of patch

The [step](../17-appendices/glossary.md#step) first unpacks the port's tarball into `build/tmp`.
It does this with `extract_port_source`, a helper that reads the
[recipe](../17-appendices/glossary.md#recipe) in `ports/core/base/patch/` and prints the path of
the unpacked directory. The step then configures, compiles and installs from inside that
directory. Configuring means running `configure`, a script in the source that inspects the system
and writes the makefiles `make` follows:

<!-- kfs:include script/phases/10_bootstrap/067_patch.sh lines=23-33 pin=af6bbf5a65e6 -->

`make DESTDIR=$SYSROOT install` places every file under `build/fs`, at the path it will have when
`build/fs` is the root. With `--prefix=/usr`, the program therefore lands at
`build/fs/usr/bin/patch`.

Nothing records that the file was installed. No package owns it until `30_foundation` installs
the port.

### The meaning of the configure options

`--host=$KDOS_TARGET`
: The system the program will run on, `x86_64-kdos-linux-musl`. configure looks for the compiler
  under that name, `x86_64-kdos-linux-musl-gcc`. It finds the cross compiler from
  [Part II](../02-cross/intro.md#the-environment) in `build/cross/bin`, a directory that
  `host.env` puts on `PATH`.

`--build=$(build-aux/config.guess)`
: The machine doing the compiling, as patch's own copy of `config.guess` names it. The build
  machine and the host are now both named, and they differ. configure therefore treats the build
  as a cross build from the start and never tries to run a program it compiled. `060_gzip.sh` to
  `068_sed.sh` all pass it this way.

`--prefix=/usr`
: The program goes to `/usr/bin` and its manual page under `/usr/share/man`.

Nothing else is passed. The root holds no `libattr` at this point, so configure builds patch
without extended-attribute support. Extended attributes are named pieces of extra data that a
filesystem can store beside a file's contents, and `libattr` is a library for reading and
writing them.

When the install is done, the step removes the source directory and touches
`build/mark/bootstrap/patch`, which creates that file as a marker. While the file exists, the step
exits at once without building, unless a build plan names it. See
[Marks and KDOS_REPLAY](intro.md#marks-and-kdos_replay).

## Built again later

This copy of patch is a stand-in. `30_foundation` installs the [patch](#port-patch) port over it.
kpkg, the KDOS package manager, adopts the file this step left (see
[Who owns a file](../../kdos/03-architecture/packaging.md#who-owns-a-file)), and from then on the
program belongs to the package.

The port build differs from this step in three ways:

- It is a native build, one whose compiler runs on the system it compiles for. It happens inside
  the [chroot](../17-appendices/glossary.md#chroot) with KDOS's own GCC, so it passes no `--host`
  or `--build`. It is also compiled with the chroot's
  [release flags](../../kdos/05-developer/writing-ports.md#the-release-flags) rather than the plain
  `-O2 -pipe -std=gnu99` that `script/env/host.env` gives this step.
- It passes `--enable-xattr` and depends on `attr`, so [`patch`]{.idx} keeps a file's extended
  attributes when it rewrites the file.
- It names `--sysconfdir=/etc`, `--mandir=/usr/share/man` and `--localstatedir=/var` explicitly.

## See also

- [Grep](066-grep.md), the step before this one, and [Sed](068-sed.md), the step after it
- [The patch port](#port-patch): its version, source and contents
- [A minimal KDOS](../../kdos/05-developer/how-kdos-is-built.md#a-minimal-kdos-10_bootstrap): the
  phase as a whole

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 21.* Previous: [20. Grep](066-grep.md) · [Contents](../README.md) · Next: [22. Sed](068-sed.md)
