# Make

GNU make is the program that carries out a build. It reads a makefile, a file that lists the things
to build (its targets) and the commands that build each one, and runs the commands needed to bring
those targets up to date. Almost every upstream build ends in a call to [`make`]{.idx}, including
every port `20_selfhost` builds. A [port](../17-appendices/glossary.md#port) is one piece of
software as the tree describes it, and `20_selfhost` is the phase of the build that follows the
bootstrap.

This step, `110_make.sh`, gives the new system a make of its own. It cross-compiles make, which
means it builds in the build container a program that will run on KDOS. The source comes from the
[make](#port-make) port's source tarball, the archive upstream publishes. The result is installed
into `build/fs`, the root being built.

The root needs its own make because every phase from `20_selfhost` on runs its commands inside
`build/fs`, in a [chroot](../17-appendices/glossary.md#chroot). There the container's own make is
out of reach.

**Source:** the archive of the [make](#port-make) port\
**Installs into:** `build/fs/usr`\
**Approximate build time:** 0.1 [SBU](../17-appendices/glossary.md#sbu)

## Installation of make

The step unpacks the port's tarball and builds in a `build` directory inside it:

<!-- kfs:include script/phases/10_bootstrap/110_make.sh lines=24-36 pin=b9bf33298357 -->

`configure` is the script that prepares the source for the build, and the options passed to it
decide what is built and where it goes. The first `make` compiles the program. The second installs
it under `$SYSROOT`, which is `build/fs`.

### The meaning of the configure options

`--host=$KDOS_TARGET`
: Build for KDOS with the cross compiler. No `--build` is given, so configure decides for itself
  whether it is cross-compiling, and concludes it is not (see
  [Part III](intro.md#the-shape-of-a-step)).

`--prefix=/usr`
: Install under `/usr`. The program goes to `/usr/bin/make`, its header `gnumake.h` to
  `/usr/include`.

`--disable-nls`
: Build no message catalogues. A message catalogue is a file that holds a program's messages
  translated into another language.

`--without-guile`
: Build make without GNU Guile, the Scheme interpreter it can embed for `$(guile …)` in makefiles.
  The root has no Guile, and naming the switch keeps configure from looking for one.

The step then removes the source and touches `build/mark/bootstrap/make`. That file is the step's
[mark](intro.md#marks-and-kdos_replay): while it exists, the step exits at once without building
again, unless a build plan names the step.

## Built again later

Make is built a second time after this step. `30_foundation`, a later phase, installs the
[make](#port-make) port in its opening run of build tools. Installing the port adopts
`/usr/bin/make`: the file this step installed by hand becomes a file of the make package (see
[What the bootstrap leaves behind](intro.md#what-the-bootstrap-leaves-behind)).

The port passes `--prefix=/usr` and `--without-guile` as this step does, with two differences:

- It adds `-std=gnu99` to the chroot's
  [release flags](../../kdos/05-developer/writing-ports.md#the-release-flags), whose own standard is
  `-std=gnu11`. This flag tells the compiler which version of the C language to accept. The
  bootstrap build already compiles as `gnu99`, the standard set by `script/env/host.env`, the
  environment file every bootstrap step reads.
- It passes no `--disable-nls`. The package still ships no translations. kpkg, the KDOS package
  manager, applies a
  [size and language policy](../../kdos/05-developer/writing-ports.md#size-and-language-policy)
  that prunes every non-English message catalogue from it.

## See also

- [GCC](100-gcc.md), the step before this one, and [kpkg](120-kpkg.md), the step after it
- [The make port](#port-make): its version, source and contents
- [The phase environment](../../kdos/05-developer/build-system.md#the-phase-environment): the
  flags a host step and a chroot step each compile with

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 27.* Previous: [26. GCC](100-gcc.md) · [Contents](../README.md) · Next: [28. kpkg](120-kpkg.md)
