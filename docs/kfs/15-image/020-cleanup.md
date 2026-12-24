# Cleaning up the root

This page explains what is removed from the root before it becomes the image, and why each
removal is needed. The root is the directory tree that holds the system being built, and the
image is made from it. Read this page if you are wondering why a file you saw in `build/fs` is
missing from the ISO, or if the image phase stopped with a complaint about Python bytecode.

`build/fs` is where the build keeps that root. By the time the image phase starts, every package
has been built inside it, and it holds what those builds left behind:

- scratch files and caches;
- built package archives;
- Python bytecode written by build tools. Bytecode is the compiled form of a Python module, kept
  in a `.pyc` file so that Python does not have to compile the source each time;
- a container store;
- whatever a tool wrote into root's home, `/root`.

The step that deals with this is `script/phases/70_image/020_cleanup.sh`. It does three things:

- it removes all of those leftovers, so that the root carries only what a package or `fs/` put
  there. `fs/` is the repository directory whose files are copied into the root as they are;
- it removes the translations and HTML manuals that no package owns;
- it fails the image when a packaged Python module has no compiled bytecode.

This page goes through the script in order.

## The switches

The script's work is divided into passes, and four of them can be turned off. These are the
switches:

<!-- kfs:include script/phases/70_image/020_cleanup.sh lines=30-34 pin=c45592f59c67 -->

Each of the four passes below is guarded by one of these variables, set in the script itself:

| Variable | Pass |
|---|---|
| `CLEAN_BUILD_CACHE` | [The build cache](#the-build-cache) |
| `CLEAN_KPKG_PACKAGES` | [The package cache](#the-package-cache) |
| `CHECK_PYCACHE` | [Python bytecode](#python-bytecode) |
| `CLEAN_UNOWNED_DOCS` | [Unowned documentation and catalogues](#unowned-documentation-and-catalogues) |

No `make` variable reaches them. To turn a pass off, edit its line in the script to `0`. The
removal of podman's stores and the reset of `/root` have no switch.

The script runs inside the [chroot](../17-appendices/glossary.md#chroot), where the root being
built is entered as `/`. Every pass works on that root, and which tree it is depends on the image
you are building:

- Under `KDOS_IMAGE=base`, `/` is the [image stage](017-stage.md). The stage is an
  [overlay](../../kdos/06-reference/glossary.md#overlay): a writable upper layer shown over a
  read-only lower layer, which here is `build/fs`. The removals land in the upper layer, so
  `build/fs` keeps its caches and its home for the next build. The bytecode and documentation
  passes read the stage's package database, the record of each installed package and the files
  it owns. The stage's database lists only the base's packages.
- Under `KDOS_IMAGE=full`, `/` is `build/fs` itself.

The step never works on `/kdos/build/fs`: in the stage that path is the overlay's lower layer.

In its log, the step reports the size of the root's own directories (`/usr`, `/etc`, `/var`,
`/opt`, `/srv`, `/root`, `/tmp`) before and after, and the bytes each pass freed. `/kdos`, the
repository bound into the chroot, is not counted.

## The build cache

<!-- kfs:include script/phases/70_image/020_cleanup.sh lines=55-68 pin=e547544be06f -->

This pass removes the scratch files and caches that building leaves behind:

- `root/.cache`, `root/.cargo` and `root/.npm`, the caches tools write into root's home.
- The contents of `/tmp` and `/var/tmp`, which are scratch. `/var/tmp` also holds the `HOME` of
  every chroot command (`HOME=/var/tmp/kdos-home`, set by `script/chroot/exec.sh`), and the
  multi-gigabyte `podman<pid>` directories an appbox bake leaves.
- `/var/cache/kpkg/work`, the work directory of
  [kpkg](../17-appendices/glossary.md#kpkg), the package manager. Each
  [port](../17-appendices/glossary.md#port), one piece of software as the tree describes it, is
  unpacked and staged there, and a build that failed leaves its directory behind.

Without this pass, all of it would go into `system.sfs`, the image's root filesystem.

`$target` is deliberately unquoted in the `rm`. The shell then expands `tmp/*` and `var/tmp/*` to
the directories' contents, so the contents are removed and the directories themselves stay.

## The package cache

<!-- kfs:include script/phases/70_image/020_cleanup.sh lines=75-84 pin=c20e8d77290e -->

This pass removes the package archives and `.pending` records from `/var/cache/kpkg/packages`,
the directory where kpkg keeps package archives. Two kinds of archive collect there:

- every package of the build, when `KDOS_MAKE_BINHOST=1`. This is why
  [010_binhost.sh](010-binhost.md) runs first;
- the packages a build with `--port-jobs` above 1 has built and not yet installed (see
  [Building in levels](../04-chroot/kpkg-install.md#building-in-levels)).

A `.pending` record names a package in this directory that is waiting to be committed, so the two
are removed together. A record left without its package would read as a build to commit that
cannot be found.

## Python bytecode

This pass removes the bytecode that no package owns, and then checks that the Python modules
packages ship have their bytecode.

kpkg compiles every Python module a package ships into checked-hash bytecode inside the package.
A checked-hash `.pyc` records a hash of its source file, and Python checks the source against
that hash when it imports the module. Because the bytecode is inside the package, each `.pyc` is
owned by the package database, and an upgrade or removal replaces it. This matters because `/usr`
is read-only on the live medium, so a module with no `.pyc` would be compiled again on every
import.

The pass is one embedded Python program, run only when [`python3`]{.idx} is installed. Its first
half reads every package's file list and removes the bytecode no package owns, anywhere under
`/usr`, `/opt`, `/etc`, `/var` and `/srv`:

<!-- kfs:include script/phases/70_image/020_cleanup.sh lines=112-159 pin=26318ff72863 -->

`canon` folds the merged-`/usr` aliases, because a package may list `./lib/x` for the file that is
on disk at `usr/lib/x`. The root has a merged `/usr`: `/bin`, `/sbin` and `/lib` are symbolic
links to the directories of the same name under `/usr`, so one file has two paths.

The bytecode no package owns is what build tools wrote while importing modules in the chroot. It
has the build's time in it, and no package would ever remove it. A `__pycache__` directory left
empty by the removal goes too.

The second half is the check:

<!-- kfs:include script/phases/70_image/020_cleanup.sh lines=161-198 pin=d693c124dc63 -->

Every `.py` a package owns under `/usr` or `/opt` must have bytecode for this interpreter at the
path `importlib.util.cache_from_source` gives. Four kinds of file are exempt:

- scripts in `/usr/bin` and `/usr/sbin`, which are run and never imported;
- `*.tmpl.py` templates;
- gcc's libstdc++ pretty printers under `/usr/share/gcc-*/python` and gdb's auto-load scripts.
  gcc is built in `20_selfhost` and `30_foundation`, before `python3` exists, so kpkg has nothing
  to compile them with, and gdb reads them only in a debugging session;
- a file this interpreter cannot compile, such as Python 2 source. It is listed in the log and
  passes, because there is no bytecode for it to have.

Any other module without bytecode stops the phase, and the log lists each path. When that
happens, the package that owns the module was built by a kpkg that does not compile bytecode, or
compiled it under another interpreter. See
[Databases stamped into the image](../../kdos/05-developer/build-system.md#databases-stamped-into-the-image).

## Unowned documentation and catalogues

This pass removes translations and manuals that no package owns. A message catalogue is a file
that holds a program's messages translated into one language.

kpkg applies its
[size and language policy](../../kdos/05-developer/writing-ports.md#size-and-language-policy) to
each package it makes, and drops every non-English message catalogue, translated manual page and
HTML manual. A file that is in no package is outside that policy, and the bootstrap is where
such a file can come from:

- [Part III](../03-bootstrap/intro.md#what-the-bootstrap-leaves-behind) installs its tools with
  no package.
- A port installed over them later adopts only the paths it ships. A bootstrap copy of a file the
  policy prunes is therefore adopted by nothing.

The bootstrap steps install none of these themselves. This pass removes any the tree carries,
whatever wrote it.

The pass is a second embedded Python program, and like the first it runs only when `python3` is
installed. Without one, the step prints that it skipped the pass and leaves what is there for
[087_gates.sh](087-gates.md) to report. The program reads the package file lists the same way,
adds the paths of `fs/` from `/var/lib/kdos/fs-manifest`, and then decides what to remove:

<!-- kfs:include script/phases/70_image/020_cleanup.sh lines=254-296 pin=0541469b754d -->

A file is removed only when no package owns it and `fs/` does not provide it, and only when the
policy would have pruned it from a package. That means one of:

- a catalogue under `usr/share/locale/<lang>/LC_MESSAGES` whose language is not English;
- anything under a `usr/share/man` directory that is not a `man<section>` one;
- an `.html`, `.htm` or `.pdf` under `usr/share/doc`.

`EXTRA` adds the files the gawk and binutils ports delete from their packages, which the policy
does not cover. A directory the pass empties is removed with it; one that was empty before is
left.

The pass walks `usr/share/locale`, `usr/share/man`, `usr/share/doc` and `usr/share/info`, and
[087_gates.sh](087-gates.md) stops the image on any unowned file still under one of those four.

## podman's stores

<!-- kfs:include script/phases/70_image/020_cleanup.sh lines=309-323 pin=9abf4339ed4b -->

A shipped root carries no container store, the directory where podman keeps the container images
it has pulled. An application's box is built on the machine that asks for it, in that user's
home. Images in `/home/kdos/.local/share/containers` or in the root store
`/var/lib/containers/storage` are therefore something a build pulled, and they would be copied
onto every installed system.

No package owns these paths, so they are removed with `rm` and not with `kpkgdel`, kpkg's
command for removing a package.

## root's home

<!-- kfs:include script/phases/70_image/020_cleanup.sh lines=333-340 pin=5d44f628e809 -->

`/root` is replaced with exactly what `fs/root` holds, with no file writable by group or others
and the directory itself at mode 0700, which lets only its owner read, write or enter it.

The reset is needed because build tools write into `/root`. The chroot's `HOME` is a scratch
directory, but a tool that names `/root` itself still writes there:

- a CMake package registry pointing into kpkg's work directories, which a later `find_package`
  run as root would consult;
- git's `safe.directory`;
- logs and telemetry dated by the build.

The installer copies the live root onto the disk, so each of these would reach every installed
system.

## What it leaves

The removals are all in the root the step runs in, which is the stage or `build/fs`, and so in
`system.sfs`, which is made from that root. `/root` on the image is `fs/root`. Nothing is written
outside that root.

## See also

- [The packaging steps](../../kdos/05-developer/build-system.md#the-packaging-steps): the step among the others
- [The package lint](../../kdos/03-architecture/packaging.md#the-package-lint): what kpkg checks in a package before it is installed
- [Anatomy of a kpkg install](../04-chroot/kpkg-install.md#package): where the bytecode is compiled into a package

<!-- book-nav -->
---

*Part XV. The image, chapter 367.* Previous: [366. The account numbers](018-accounts.md) · [Contents](../README.md) · Next: [368. The application launchers](030-launchers.md)
