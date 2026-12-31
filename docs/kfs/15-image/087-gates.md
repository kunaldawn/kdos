# The image gates

This page explains the last checks the tree must pass before it becomes an image, and what to do
when one of them stops the build. The tree is the directory of files that will be the root of the
finished system. Read this page when the image phase fails in `087_gates.sh`.

Every package passed the [package lint](../17-appendices/glossary.md#package-lint) when it was
built. Some faults are visible only in the finished tree, where every package sits beside every
other:

- a library a program loads from a package it never declared;
- a script whose interpreter is not installed;
- a [desktop entry]{.idx} (the file that puts a program in the application menu) whose program is
  missing;
- a link into a package that was swept (uninstalled by the
  [orphan sweep](040-orphans.md) earlier in the phase);
- a QML module the base left out. QML is the language Qt programs use to describe their
  interfaces, and the [base](../17-appendices/glossary.md#base) is the subset of packages the ISO
  carries;
- an account in `/etc/passwd` that an upstream install wrote into the build chroot, which no
  package records and no removal takes away, or a system account that can log in;
- a network driver whose firmware file is packaged and not on the image, so the machine it drives
  has no network to fetch the file with.

`script/phases/70_image/087_gates.sh` looks for these faults. It runs six checks over the tree
that is about to become the image, and stops the phase on their findings. It does this before the
initramfs and the ISO are written. The
[initramfs](../../kdos/06-reference/glossary.md#initramfs) is the small file system the kernel
starts from, and the ISO is the disc image you download and boot.

Three details qualify that summary:

- The first check stops the phase only for what it finds under the four directories that hold
  manuals, documentation and translations. Everything else it finds is a report.
- A build with `KDOS_MAKE_BINHOST=1` adds a seventh check, over the
  [binhost](../17-appendices/glossary.md#binhost) that [010_binhost.sh](010-binhost.md) wrote.
- Two last reports, which never stop the phase, list the packages that install no licence text
  and the packages that ship DWARF debugging information.

## The step

<!-- kfs:include script/phases/70_image/087_gates.sh lines=90-170 pin=242e1263c552 -->

The step runs inside the [chroot](../17-appendices/glossary.md#chroot), the root being built
entered as `/`. The first five checks are Python programs in `testing/`. `script/chroot/exec.sh`
binds that directory read-only at `/kdos/testing` in the chroot, so the checks can read it and
cannot change it. The sixth check is `script/lib/imageset.py`, the script that chose the base.

The checks read the phase lists and recipes of the repository, so the step changes into `/kdos`
first. Each check is given `--root /`, which is the root being built.

Every check runs before the step decides whether to stop. A finding in the first check does not
hide the others, so one failed build prints every problem the tree has, not only the first.

## The six checks

Each check looks for one family of faults. The entries below say what each one reads, what it
reports and which findings stop the phase. After the six checks come the binhost check, the
licence report and the debugging information report.

`testing/unowned.py`
: Lists every file and symlink that no package's [manifest]{.idx} and no path of `fs/` provides. A
  manifest is the list of files a package installed, and `fs/` is the directory of the repository
  whose files are copied into the root. An unowned file is removed by no package removal and
  replaced by no update. It was written outside a package's
  [staging tree](../17-appendices/glossary.md#staging-tree), or by a tool run against the live
  root, or it was lost from a manifest. Some paths are expected to have no owner, and the check
  subtracts them: mount points, scratch, homes, the state of
  [kpkg](../17-appendices/glossary.md#kpkg) (the package manager), kpkg and kinstall themselves,
  and what is generated over every package (the shared indexes, the launcher table, the source
  offer, KDOS's licence text, the initramfs and its module list). A `LICENSE`
  link to that licence text belongs to the package kpkg built it into, and one no package owns is
  reported. The report covers the whole tree. A finding stops the phase only under
  `usr/share/locale`, `usr/share/man`, `usr/share/doc` or `usr/share/info`, the four
  `--fail-under` directories, where the check prints a `FAIL unowned` line for each path.
  [020_cleanup.sh](020-cleanup.md) has already removed every unowned file there that kpkg's
  [size and language policy](../../kdos/05-developer/writing-ports.md#size-and-language-policy)
  prunes from a package. What is left in those four directories is therefore a manual or a
  translation catalogue that would ship and that no removal or update would ever touch. Any other
  unowned file is reported and passes.

`testing/linkcheck.py`
: Reads every file the package manifests name, and fails on three kinds of finding. The first
  concerns shared libraries. An ELF file is a compiled program or library, and its `DT_NEEDED`
  entries name the libraries it loads. The check resolves each `DT_NEEDED` the way the loader of
  [musl](../../kdos/06-reference/glossary.md#musl), the C library, resolves it. It fails when the
  library lands in a package outside the consumer's transitive `depends`, which means the packages
  it depends on and the packages those depend on in turn. Such a dependency was supplied only by
  the build order, and a removal, a parallel build or an update can take it away. The second kind
  is a script's `#!` interpreter, or an ELF file's interpreter, that does not resolve in the root.
  The third is one process that would map both `libcrypto.so.3` and `libcrypto.so.4`. musl would
  bind their symbols to whichever was loaded first. The check also prints warnings that do not
  fail.

`testing/entrycheck.py`
: Looks for references that point at nothing. It fails on four things: a symlink that resolves to
  nothing; a desktop entry's or D-Bus service's `Exec=` whose program is not in the root; a
  visible desktop entry whose `Icon=` no icon theme provides; and a udev rule's `RUN`, `PROGRAM`
  or `IMPORT{program}` whose program does not exist. D-Bus is the message bus programs use to call
  each other, and udev is the service that reacts when a device appears. Each of these faults does
  nothing at run time without saying why. The menu shows a launcher that starts nothing, the bus
  activates nothing, the menu draws a blank, and udev logs the failure at debug level.

`testing/accountcheck.py`
: Reads `/etc/passwd`, `/etc/group` and `/etc/shadow`, and the repository's `fs/` and port hooks
  through `--tree /kdos`. It fails on an account or group that neither `fs/etc/passwd`,
  `fs/etc/group`, a `useradd` or `groupadd` in a port's `postinstall.sh` nor a boot script under
  `fs/etc/init.d` creates. The usual source is an upstream install that runs `useradd` itself:
  the install runs in the chroot, so it writes the image's own account files, with `/bin/bash` as
  the shell. It also fails on an account below uid 1000, other than `root` and `plasma-setup`,
  whose shell is not `nologin` or `false` or whose password hash is not locked with `!` or `*`
  (see [System accounts](../../kdos/03-architecture/security-model.md#system-accounts)).

`testing/firmwarecheck.py`
: Reads the `firmware:` list of every network, Bluetooth and WWAN module under `/lib/modules` with
  `modinfo`, and looks each file up in `/usr/share/kdos/firmware-map`, which says which
  [firmware port](#port-linux-firmware) ships it. It fails when a port ships the file and
  `/lib/firmware` does not hold it: the port is not in `ports/base`, or the rule that shares the
  files out has moved this one. `testing/firmware.allow` lists the files the medium does without
  on purpose, the server cards' among them, each with its reason. A file that no port ships is
  reported and stops nothing, because a driver names every firmware version it accepts (see
  [firmwarecheck.py](../../kdos/05-developer/testing.md#firmwarecheckpy)).

`script/lib/imageset.py --verify`
: Runs under `KDOS_IMAGE=base` only. It looks for a package kept in the image that needs something
  the image dropped. When a package is installed, kpkg records its run-time needs in
  `/var/lib/kpkg/db/.needs/<name>`: its sonames (the names of the shared libraries it loads), its
  `#!` interpreters, its QML and Python imports and its recipe's `runtime =` words; see
  [Run-time needs](../../kdos/03-architecture/packaging.md#run-time-needs). The check reads that
  record for each kept package and resolves each need, which it calls an edge, in the stage. The
  stage is the tree being checked, trimmed to the base. An edge nothing in the stage provides is
  looked up in `--full /kdos/build/fs`, the tree the stage was trimmed from. If a package there
  provides it, the check prints
  `FAIL <package>: <edge>: only <provider> provides it, and the image drops it`. Two cases are
  counted and do not fail. A package with no record (installed before records were kept) is
  counted as unmeasured, and an edge nothing in either tree provides is counted too. Under
  `KDOS_IMAGE=full` nothing is dropped and the step says so.

The binhost's `N:` lines
: Runs under `KDOS_MAKE_BINHOST=1` only, when `/kdos/build/binhost/PACKAGES` exists. That file is
  the binhost's index, made of blocks of lines called stanzas. A current package stanza is one
  with an `E:` and no `O:`. It must carry an `N:` line, which lists the build-only ports the
  package needs at run time (see [010_binhost.sh](010-binhost.md#the-index)). A stanza without
  one means the package has no run-time needs record in the build tree, so `kdos update install`
  would keep every build-only dependency of it. The check prints
  `FAIL <n> binhost package(s) carry no N: line (no run-time needs record): <names>`. Rebuilding
  each named port records its needs.

The licence texts
: A report, never a failure. It lists every installed package that owns a file and has no
  `/usr/share/licenses/<name>`. A package of our own whose licence names `MIT` carries a
  link to KDOS's text from kpkg, so it is listed only when it is of another licence alone and its
  `build.sh` installs no text. The ports in `LICENCE_TEXTLESS` are printed apart, on a line
  `no text in the source, as expected:`. They are `sqlite`, `snooze`, `iana-etc`,
  `debian-dep11` and `fwupd-snapshot`, whose sources hold no text: public-domain and CC0 code and
  data, and data published under terms no file carries. Any other name appears on the line
  `<n> package(s) install no /usr/share/licenses/<name>:`. It is a port whose source keeps its
  text where kpkg does not look, and its `build.sh` should install it (see
  [What kpkg does around build.sh](../../kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh)).

`testing/debuginfo.py`
: A report, never a failure. It sums the DWARF sections of every ELF file under `/usr`, by
  package, and prints the table and the total. A total over its 1 MiB threshold adds the line
  `a report: the image is not stopped on it`. A program keeps the DWARF of the `libgcc.a` pieces
  it linked until its port is rebuilt against the stripped `libgcc` of [gcc](#port-gcc); a port
  of its own that compiles with `-g` is fixed by a flag in its recipe (see
  [Debug information](../../kdos/05-developer/writing-ports.md#debug-information)).

Under `KDOS_IMAGE=base` the tree is the [image stage](017-stage.md), trimmed to the base. That
makes `linkcheck.py`, `entrycheck.py` and `imageset.py --verify` also the proof that the base's
closure is whole: everything a base package needs is in the base. A library, an interpreter, a
program, a QML module or a Python package that a base package needs, and that went with the
packages `017_stage.sh` removed, is a finding. The fix is a `depends =` or `runtime =` the recipe
lacks, or a name to add to `ports/base`. Only `imageset.py --verify` sees a QML or a Python
import, and only for a package installed since its needs were recorded.

The exact rules of each check, their exemptions and how to run them by hand are in
[Files nothing owns](../../kdos/05-developer/testing.md#files-nothing-owns),
[Run-time references](../../kdos/05-developer/testing.md#run-time-references),
[Links, launchers and rules](../../kdos/05-developer/testing.md#links-launchers-and-rules) and
[accountcheck.py](../../kdos/05-developer/testing.md#accountcheckpy).

## When it stops the phase

When the phase stops here, start by finding which check stopped it. Each check marks its findings
in its own way:

| Check | What it prints |
|---|---|
| `unowned.py` | A `FAIL unowned` line for each path it stops on |
| `linkcheck.py` | A `FAIL` line for each finding |
| `entrycheck.py` | A line naming the kind of each finding (`link`, `exec`, `icon` or `udev`), and a count of each at the end |
| `accountcheck.py` | A `FAIL unrecorded`, `FAIL login shell`, `FAIL password` or `FAIL hook shell` line for each finding |
| `imageset.py --verify` | A `FAIL` line for each edge met only outside the base, and an `imageset: verify:` count line |
| The binhost check | One `FAIL` line naming its packages |

All of these lines are in the step's log, `build/logs/70_image/<NNNN>_gates.sh.log` (see
[Step logs](../../kdos/05-developer/build-system.md#step-logs)).

The fix is usually in a recipe:

- a missing `depends`;
- a package that installs a link to a file it does not ship;
- a desktop entry naming the wrong program;
- a build that installs a manual outside its package;
- an upstream install that creates an account, which a patch beside the recipe stops.

Rebuild the port, then run the image phase again. Nothing earlier needs to run. This command
rebuilds `<port>` in the phase that lists it and then runs the image phase:

```bash
make build BUILD_ARGS="--phases <phase>,70_image --rebuild <port>"
```

An account `accountcheck.py` reports as unrecorded is also already in `build/fs`, and a rebuild
does not remove it: [000_file_system.sh](../03-bootstrap/000-file-system.md) merges the account
files and deletes no line. Remove it there, as root, before running the image phase again;
`userdel` removes the group of the same name with it:

```bash
userdel -R "$PWD/build/fs" <account>
```

You can run the checks on your machine over `build/fs` without a build:

| Check | Command |
|---|---|
| Files nothing owns | `make unowned` |
| Run-time references | `make linkcheck` |
| Links, launchers and rules | `make entrycheck` |
| Accounts and groups | `python3 testing/accountcheck.py --root build/fs` |
| The base's run-time needs | `python3 script/lib/imageset.py --root build/fs --verify` |

The last command fails a kept package whose edge only a dropped package of `build/fs` provides.
For packages with no record, measure them first with `kpkg needs --scan` and pass the directory
with `--needs` ([Run-time needs](../../kdos/03-architecture/packaging.md#run-time-needs)).

Two things differ from the build when you run the checks this way:

- `build/fs` holds every package, so under `KDOS_IMAGE=base` these commands check the whole tree
  and not the base. Only this step checks the stage, which exists only while a step runs.
- `build/fs` belongs to root, so run the commands from a container or as root; see
  [The other harnesses](../../kdos/05-developer/testing.md#the-other-harnesses).

## Why it runs here

The step's place in the phase decides what it can prove. It runs after the trim, the orphan sweep
and every index, so it checks exactly what the image carries. It runs before `090_initramfs.sh`
and `110_iso.sh`, so a tree that fails is never written into an image.

Those later steps do write files into the root: the initramfs and its module list, and the source
offer from `105_ports.sh`. These files are generated, and `unowned.py` subtracts them, as it does
KDOS's licence text from `000_file_system.sh`.

## What it leaves

Nothing. The step only reads the tree.

## See also

- [The other harnesses](../../kdos/05-developer/testing.md#the-other-harnesses): every tree check and what it proves
- [The package lint](../../kdos/03-architecture/packaging.md#the-package-lint): the checks made on each package as it is built
- [A build that failed](../../kdos/05-developer/build-troubleshooting.md): reading a failed step

<!-- book-nav -->
---

*Part XV. The image, chapter 378.* Previous: [377. The software catalogue](086-swcatalog.md) · [Contents](../README.md) · Next: [379. The image ledger](088-ledger.md)
