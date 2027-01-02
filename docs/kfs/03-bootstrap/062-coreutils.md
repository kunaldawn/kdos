# Coreutils

Coreutils is the basic command line: `ls`, `cp`, `install` and about a hundred more. Every `build.sh`
uses them. This copy has no optional library; the port replaces it in `30_foundation`.

**Source:** the [coreutils](#port-coreutils) port\
**Approximate build time:** 0.9 SBU

## Installation of coreutils

<!-- kfs:include script/phases/10_bootstrap/062_coreutils.sh lines=23-41 pin=6f6bfeeb1a74 -->

### The meaning of the configure options

`FORCE_UNSAFE_CONFIGURE=1`
: Let configure run as root, as for [tar](061-tar.md#the-meaning-of-the-configure-options). Here it changes
  nothing, and the port needs it.

`fu_cv_sys_stat_statvfs=n`
: Make `df` and `stat -f` use `statfs`. musl's `statvfs` keeps only half of a file system's id.

`--without-openssl`, `--without-libgmp`
: Use coreutils' own code for checksums and for large numbers. Neither library is in the root.

`--without-selinux`, `--disable-acl`, `--disable-xattr`, `--disable-libcap`
: Leave out features whose libraries are not in the root. `cp -a` from this build copies data, modes,
  owners and times, and nothing more.

`--enable-install-program=arch,hostname`
: Install these two as well, which coreutils leaves out by default.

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
[`uniq`]{.idx}, [`unlink`]{.idx}, [`users`]{.idx}, [`vdir`]{.idx}, [`wc`]{.idx}, [`who`]{.idx}, [`whoami`]{.idx} and [`yes`]{.idx}

**Installed library:** [`libstdbuf.so`]{.idx} in `/usr/libexec/coreutils`, used by `stdbuf`

## Built again later

The [coreutils](#port-coreutils) port, in `30_foundation`, adds GMP, ACLs, extended attributes and
file capabilities. It also builds `who`, `users` and `pinky` against utmps; in this copy they list
nobody.

## See also

- [The base userland](../../kdos/03-architecture/packaging.md#the-base-userland): the constraints on the port's configure line

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 16.* Previous: [15. Tar](061-tar.md) · [Contents](../README.md) · Next: [17. Diffutils](063-diffutils.md)
