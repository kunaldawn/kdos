# Gawk

gawk is GNU awk. awk is a small language for scanning text for patterns and acting on the lines
that match. On KDOS, gawk is also the program you get when you run `/usr/bin/awk`.

Configure scripts and makefiles run awk constantly, and GCC's build does too. This step builds
gawk with no optional library. This page shows the commands of
`script/phases/10_bootstrap/065_gawk.sh` and explains them.

**Source:** the archive of the [gawk](#port-gawk) port\
**Installs into:** `build/fs/usr` and `build/fs/etc/profile.d`\
**Approximate build time:** 0.3 SBU

An [SBU](../17-appendices/glossary.md#sbu) is a standard build unit, the unit in which this book
gives every build time.

## Installation of gawk

<!-- kfs:include script/phases/10_bootstrap/065_gawk.sh lines=23-42 pin=985a780b7e83 -->

### The meaning of the configure options

`--host=$KDOS_TARGET`, `--build=$(build-aux/config.guess)`, `--prefix=/usr`
: A cross build, installed under `/usr` (see [Part III](intro.md#the-shape-of-a-step)). A cross
  build compiles a program on one kind of system to run on another.

`--sysconfdir=/etc`
: Install gawk's profile scripts in `/etc/profile.d` rather than under `/usr/etc`. A profile
  script is one a login shell reads when it starts, and `/etc/profile.d` is where the system's
  profile reads them.

`--without-readline`
: Build gawk's debugger, `gawk -D`, with plain line input. readline is the library that would
  give it line editing, and it is built in [step 070](070-readline.md), after this one.

`--without-mpfr`
: Build without arbitrary-precision arithmetic, so `gawk -M` is not available. MPFR, the library
  that provides it, is not in the root, which is the system being built in `build/fs`.

`--disable-nls`
: Build no message catalogues. A message catalogue holds a program's messages translated into
  another language.

After the install, the `rm` deletes two files:

- `gawk.csh`, the C-shell variant of the profile script.
- `gawknotes.info`, the maintainers' notes.

The gawk port leaves both out of its package. A copy installed here would therefore never be
replaced or removed (see [Part III](intro.md#what-the-bootstrap-leaves-behind)). `gawk.sh` stays,
and the port installs over it.

## Contents of gawk

**Installed programs:** [`gawk`]{.idx}, `gawk-` followed by the version (a second name for the
same file), [`awk`]{.idx} (a symbolic link to `gawk`) and [`gawkbug`]{.idx}; [`grcat`]{.idx} and
[`pwcat`]{.idx} in `/usr/libexec/awk`.

**Installed libraries:** the dynamic extensions in `/usr/lib/gawk`, such as [`filefuncs.so`]{.idx},
[`inplace.so`]{.idx}, [`readdir.so`]{.idx} and [`time.so`]{.idx}.

**Installed files:** [`/etc/profile.d/gawk.sh`]{.idx}, the awk library functions in `/usr/share/awk`,
and [`gawkapi.h`]{.idx}, the header a dynamic extension is compiled against.

The [gawk](#port-gawk) port's page describes each program.

## Built again later

The [gawk](#port-gawk) port builds gawk again in `20_selfhost`:

- It is built inside the [chroot](../17-appendices/glossary.md#chroot), with readline, MPFR and GMP
  installed before it.
- It swaps the two `without` switches for `--with-mpfr` and `--with-readline`, so its `gawk` links
  libreadline, libmpfr and libgmp.
- [kpkg](../17-appendices/glossary.md#kpkg), the package manager, adopts the files this step
  installed, so they become the package's files.

The port deletes `gawk.csh` and `gawknotes.info` from its package, as this step does.

## See also

- [Part III](intro.md): the bootstrap
- [Grep](066-grep.md): the next step
- [The base userland](../../kdos/03-architecture/packaging.md#the-base-userland): which package owns `awk`

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 19.* Previous: [18. Findutils](064-findutils.md) · [Contents](../README.md) · Next: [20. Grep](066-grep.md)
