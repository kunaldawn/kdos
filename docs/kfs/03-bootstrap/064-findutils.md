# Findutils

GNU findutils is a set of tools for finding files. This step installs two of them:

- `find` walks a directory tree and acts on what it finds.
- `xargs` turns a list into command lines.

Build systems and install scripts use both.

The source also carries [`locate`]{.idx} and [`updatedb`]{.idx}. KDOS takes those two from plocate
instead, so this step deletes them after the install. This page shows the commands of
`script/phases/10_bootstrap/064_findutils.sh` and explains them.

**Source:** the archive of the [findutils](#port-findutils) port\
**Installs into:** `build/fs/usr`\
**Approximate build time:** 0.5 SBU

An [SBU](../17-appendices/glossary.md#sbu) is the standard build unit, the measure of time this
book uses for every build.

## Installation of findutils

The step unpacks the source, configures it, builds it and installs it into the new system's tree.
It then deletes the `locate` files.

<!-- kfs:include script/phases/10_bootstrap/064_findutils.sh lines=23-44 pin=d9dbb9187d61 -->

### The meaning of the configure options

`--host=$KDOS_TARGET`, `--build=$(build-aux/config.guess)`, `--prefix=/usr`
: These three make a cross build, installed under `/usr`. A cross build is one where the compiler
  runs on one system and produces programs for another (see
  [Part III](intro.md#the-shape-of-a-step)).

`--localstatedir=/var/lib/locate`
: Where `updatedb` would keep its database. The `locate` half is deleted below, so the only trace
  of this switch is the empty directory, which the `rmdir` removes.

`--disable-nls`
: Build no message catalogues. A message catalogue is a file that holds a program's messages
  translated into another language.

### Removing locate

After the install, the step deletes `locate`, `updatedb` and their helper `frcode`, together with
their manual pages. KDOS gets these commands from the [plocate](#port-plocate) port, which provides
`/usr/bin/locate` and `/usr/sbin/updatedb`.

The step deletes its own copies because the findutils port leaves these files out of its package.
A file installed here would therefore be adopted by no package: no package would record it as its
own (see [What the bootstrap leaves behind](intro.md#what-the-bootstrap-leaves-behind)). Here is
what would happen to each file left in place:

- plocate's `locate` would take over a `/usr/bin/locate` left here.
- Nothing would ever replace `/usr/bin/updatedb`, `frcode` or the manual pages.
- findutils' `updatedb` would run in place of plocate's, because the profile's `PATH` lists
  `/usr/bin` before `/usr/sbin`. `PATH` is the list of directories the shell searches for a
  command, in order.

`rmdir` removes `/var/lib/locate` only when it is empty. Its `|| true` keeps a missing or
non-empty directory from stopping the step.

## Contents of findutils

**Installed programs:** [`find`]{.idx} and [`xargs`]{.idx}.

The [findutils](#port-findutils) port's page describes each program.

## Built again later

The [findutils](#port-findutils) port, in `30_foundation`, installs the same two programs. When it
does, kpkg, the KDOS package manager, adopts the files this step installed.

The port's build differs from this step in three ways:

- It applies `updatedb-copyright-pipe.patch`. The rule that generates `updatedb` means to pipe
  [`sed`]{.idx}'s output into `grep`. As released, it hands `grep` and `.` to `sed` as file names
  instead. The patch adds the missing `|`.
- It adds `--without-selinux`.
- It deletes the same `locate` files from its package. It also deletes the directories they leave
  empty: `/usr/libexec`, `/usr/share/man/man5` and `/var`.

## See also

- [Part III](intro.md): the bootstrap, and [why an unowned file must not be left behind](intro.md#what-the-bootstrap-leaves-behind)
- [Finding a file by name](../../kdos/02-user-guide/administration.md#finding-a-file-by-name): the `locate` and `updatedb` KDOS ships
- [Gawk](065-gawk.md): the next step

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 18.* Previous: [17. Diffutils](063-diffutils.md) · [Contents](../README.md) · Next: [19. Gawk](065-gawk.md)
