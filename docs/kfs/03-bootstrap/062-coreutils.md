# Coreutils

GNU coreutils is the basic command line: `ls`, `cp`, `mv`, `rm`, `cat`, `mkdir`, `chmod`, `sort`,
`install` and about a hundred more. You need it this early because every `build.sh`, the build
script of a port, that the next phase, `20_selfhost`, runs uses these commands.

This step builds a plain copy with no optional library at all. The full
[port](../17-appendices/glossary.md#port) replaces it in `30_foundation`, a later
[phase](../17-appendices/glossary.md#phase) of the build. This page shows the commands of
`script/phases/10_bootstrap/062_coreutils.sh` and explains each switch.

**Source:** the archive of the [coreutils](#port-coreutils) port\
**Installs into:** `build/fs/usr`\
**Approximate build time:** 0.9 SBU

## Installation of coreutils

The step unpacks the source, runs its `configure` script, compiles with `make`, and installs the
result into the root being built, `build/fs`. The `configure` script is the part of the source
that inspects the system and decides what to build; the switches below steer it.

<!-- kfs:include script/phases/10_bootstrap/062_coreutils.sh lines=23-41 pin=6f6bfeeb1a74 -->

### The meaning of the configure options

`FORCE_UNSAFE_CONFIGURE=1`
: coreutils' configure refuses to run as root, the administrator account, unless this is set. The
  refusal comes out of a test program. This step is a cross build: it compiles, in the build
  container, programs that run on KDOS. A cross build never runs test programs, so here the
  variable changes nothing. The same is true for
  [tar](061-tar.md#the-meaning-of-the-configure-options). The port needs the variable, because it
  is built natively as root.

`fu_cv_sys_stat_statvfs=n`
: Answer configure's `statvfs` check in advance with "no". `statvfs` and `statfs` are two C
  library functions that report figures about a file system. With this answer, `df` and
  `stat -f` read those figures with `statfs`.

  The reason is musl, the C library KDOS uses. musl's `statvfs` keeps only 32 bits of the file
  system id. With it, `stat -f -c %i` would print an id whose high half is zero, and that id would
  match no other tool's id for the same file system. The port sets the same answer; see
  [The base userland](../../kdos/03-architecture/packaging.md#the-base-userland).

`--host=$KDOS_TARGET`, `--build=$(build-aux/config.guess)`, `--prefix=/usr`
: Together these ask for a cross build, installed under `/usr`. See
  [Part III](intro.md#the-shape-of-a-step).

`--disable-nls`
: Build no message catalogues, the files that hold a program's messages translated into other
  languages.

`--without-openssl`
: Use gnulib's own digest code in `md5sum`, the `sha*sum` programs and `cksum`, and in
  `sort --random-sort`. A digest, or hash, is a short fingerprint computed from data. gnulib is
  a collection of portable source code that GNU programs, coreutils among them, compile into
  themselves.

  Left to its default, configure takes those hashes from OpenSSL's libcrypto whenever it finds
  OpenSSL 3 or later. OpenSSL is not in the root. The port passes the same switch, so the two
  builds compute digests with the same code.

`--without-selinux`
: Build no SELinux support. SELinux is a security system in the Linux kernel.

`--without-libgmp`
: Build `expr` and `factor` with gnulib's own arbitrary-precision arithmetic, which is arithmetic
  on numbers too large for the processor's own integer types. GMP, a library for the same job, is
  not in the root.

`--disable-acl`, `--disable-xattr`, `--disable-libcap`
: Build without three kinds of extra file information:

  - access control lists (ACLs), which grant permissions beyond the usual owner, group and others;
  - extended attributes, which are named pieces of data attached to a file;
  - file capabilities, which give a program selected privileges of root.

  Their libraries, libacl, libattr and libcap, are not in the root. `cp -a` from this build
  copies data, modes, owners and times, and nothing more.

`--enable-install-program=arch,hostname`
: Also install `arch` and `hostname`, which coreutils leaves out by default.

## Contents of coreutils

**Installed programs:** `[`, [`arch`]{.idx}, [`b2sum`]{.idx}, [`base32`]{.idx}, [`base64`]{.idx}, [`basename`]{.idx}, [`basenc`]{.idx}, [`cat`]{.idx},
[`chgrp`]{.idx}, [`chmod`]{.idx}, [`chown`]{.idx}, [`chroot`]{.idx}, [`cksum`]{.idx}, [`comm`]{.idx}, [`cp`]{.idx}, [`csplit`]{.idx}, [`cut`]{.idx}, [`date`]{.idx}, [`dd`]{.idx}, [`df`]{.idx},
[`dir`]{.idx}, [`dircolors`]{.idx}, [`dirname`]{.idx}, [`du`]{.idx}, [`echo`]{.idx}, [`env`]{.idx}, [`expand`]{.idx}, [`expr`]{.idx}, [`factor`]{.idx}, [`false`]{.idx}, [`fmt`]{.idx},
[`fold`]{.idx}, [`groups`]{.idx}, [`head`]{.idx}, [`hostid`]{.idx}, [`hostname`]{.idx}, [`id`]{.idx}, [`install`]{.idx}, [`join`]{.idx}, [`link`]{.idx}, [`ln`]{.idx}, [`logname`]{.idx},
[`ls`]{.idx}, [`md5sum`]{.idx}, [`mkdir`]{.idx}, [`mkfifo`]{.idx}, [`mknod`]{.idx}, [`mktemp`]{.idx}, [`mv`]{.idx}, [`nice`]{.idx}, [`nl`]{.idx}, [`nohup`]{.idx}, [`nproc`]{.idx},
[`numfmt`]{.idx}, [`od`]{.idx}, [`paste`]{.idx}, [`pathchk`]{.idx}, [`pinky`]{.idx}, [`pr`]{.idx}, [`printenv`]{.idx}, [`printf`]{.idx}, [`ptx`]{.idx}, [`pwd`]{.idx}, [`readlink`]{.idx},
[`realpath`]{.idx}, [`rm`]{.idx}, [`rmdir`]{.idx}, [`seq`]{.idx}, [`sha1sum`]{.idx}, [`sha224sum`]{.idx}, [`sha256sum`]{.idx}, [`sha384sum`]{.idx}, [`sha512sum`]{.idx},
[`shred`]{.idx}, [`shuf`]{.idx}, [`sleep`]{.idx}, [`sort`]{.idx}, [`split`]{.idx}, [`stat`]{.idx}, [`stdbuf`]{.idx}, [`stty`]{.idx}, [`sum`]{.idx}, [`sync`]{.idx}, [`tac`]{.idx}, [`tail`]{.idx},
[`tee`]{.idx}, [`test`]{.idx}, [`timeout`]{.idx}, [`touch`]{.idx}, [`tr`]{.idx}, [`true`]{.idx}, [`truncate`]{.idx}, [`tsort`]{.idx}, [`tty`]{.idx}, [`uname`]{.idx}, [`unexpand`]{.idx},
[`uniq`]{.idx}, [`unlink`]{.idx}, [`users`]{.idx}, [`vdir`]{.idx}, [`wc`]{.idx}, [`who`]{.idx}, [`whoami`]{.idx} and [`yes`]{.idx}, each a program of its own.

**Installed library:** [`libstdbuf.so`]{.idx} in `/usr/libexec/coreutils`. `stdbuf` preloads it
into the command it runs, which means the library is loaded before any other. Once loaded, it
changes that command's buffering.

The [coreutils](#port-coreutils) port's page describes each program.

## Built again later

This copy is temporary. The [coreutils](#port-coreutils) port, in `30_foundation`, installs the
same programs under the same names, and [kpkg](../17-appendices/glossary.md#kpkg), the KDOS
package manager, adopts the files this step installed.

The port keeps `fu_cv_sys_stat_statvfs=n`, `--without-openssl`, `--without-selinux` and the two
extra programs. It turns on what this build leaves out:

- `--with-libgmp` builds `expr` and `factor` against GMP, and stops configure if GMP is missing.
- `--enable-acl`, `--enable-xattr` and `--enable-libcap` let `cp -a` and `mv` carry ACLs and
  extended attributes, and `ls` show file capabilities.
- `CPPFLAGS=-I/usr/include/utmps` and `LIBS="-lutmps -lskarnet"` build `who`, `users` and `pinky`
  against utmps, so they read the login records `utmpd` keeps. In this build the three programs
  use musl's own utmp functions, which are stubs: they do nothing, so the programs report no one.

The reasons for each are in [The base userland](../../kdos/03-architecture/packaging.md#the-base-userland).

## See also

- [Part III](intro.md): the bootstrap, and what every step has in common
- [The base userland](../../kdos/03-architecture/packaging.md#the-base-userland): the constraints on the port's configure line
- [Login records](../../kdos/03-architecture/boot-and-init.md#login-records): utmps and `utmpd`

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 16.* Previous: [15. Tar](061-tar.md) · [Contents](../README.md) · Next: [17. Diffutils](063-diffutils.md)
