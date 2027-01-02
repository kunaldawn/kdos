# kdosbuild

`kdosbuild` is the program that runs the build. `make build` starts it in the container: it goes
through the [phases](../17-appendices/glossary.md#phase) in order, runs each
[step](../17-appendices/glossary.md#step), and logs it.

It is compiled from `src/devtools/kdosbuild/` by `script/kdosbuild.sh`, into `build/.kdosbuild`, when
its sources or the compiler have changed. Everything you put in `BUILD_ARGS` reaches it.

## Running a build

```bash
make build
```

On a terminal it first opens the **startup picker**. Choose *start fresh* to run every phase on the
tree as it stands. Choosing a snapshot replaces the tree with it and continues after it. The picker's
[keys](../../kdos/05-developer/build-system.md#the-startup-picker) also turn on the writing of
snapshots.

The [build screen](../../kdos/05-developer/build-system.md#the-build-screen) then shows the steps on
the left and the log of the selected one on the right.

To write the build to a file, ask for plain lines, or the file gets the full screen, and name the
starting point yourself:

```bash
make build BUILD_ARGS="--fresh --plain" > build.log 2>&1
```

`--fresh` skips the picker. It does not empty the tree, so whatever is already built is skipped;
[Starting from nothing](build-tree.md#starting-from-nothing) says how to empty it.

**Run a long build in `tmux` or `screen`.** A build dies with the shell that started it.

## Phases

Each directory under `script/phases/` whose name starts with a number is a phase, and they run in
sorted order:

```bash
ls script/phases
```

```text
00_cross  10_bootstrap  20_selfhost  30_foundation  31_compilers  40_lang  41_system
42_graphics  43_toolkits  44_apps  50_desktop  60_kernel  70_image
```

A phase can also be named without its number, as `system`. `phase.env` in its directory holds its
title, what its snapshot archives, and the
[environment](../../kdos/05-developer/build-system.md#the-phase-environment) its steps build in. The
first two phases run in the container and the others in the
[chroot](../17-appendices/glossary.md#chroot).

**A script phase** holds numbered shell scripts, one step each. `00_cross`, `10_bootstrap` and
`70_image` are script phases.

**A package phase** holds a list of ports: [`packages.txt`]{.idx}, or a directory `packages.d/` with a
file for each [shelf](../17-appendices/glossary.md#shelf).
[`kpkgdepends`](../17-appendices/glossary.md#kpkgdepends) puts the list in install order, and each port
is a step. This is the step of `pv`:

```bash
script/chroot/exec.sh bash -c 'source script/phases/41_system/phase.env && kpkg install pv'
```

A port that is installed, and whose [recipe hash](../17-appendices/glossary.md#recipe-hash) has not
changed, is not built again. The screen shows it dimmed, as `installed`.
[Anatomy of a kpkg install](../04-chroot/kpkg-install.md) goes through one install.

## When a step fails

A failed step stops the build, and the screen opens a panel on it. Read its log,
`build/logs/<phase>/<NNNN>_<name>.log`, and look the error up in
[Build troubleshooting](../../kdos/05-developer/build-troubleshooting.md).

When you have fixed the cause, run the phase again from the
[failure panel](../../kdos/05-developer/build-system.md#retrying-a-failed-phase), or from the command
line as below.

## Resuming and restoring

To continue a build that stopped, name the phase it stopped in:

```bash
make build BUILD_ARGS="--continue-from 41_system"
```

The phases before it are skipped, and so is every port already built. Do not name an earlier phase with
`--snapshot` on: its snapshot would be replaced by an archive of the later tree.

To go back to a snapshot and lose what was built after it:

```bash
make build BUILD_ARGS="--restore 20_selfhost"
```

The build then continues with the next phase. Both flags take a phase's directory name, its short name,
its position counted from 1, or `latest` for the last phase with a snapshot.

## Writing and listing snapshots

[Snapshots]{.idx term="snapshot"} are written only when you ask:

```bash
make build BUILD_ARGS="--fresh --snapshot"
```

Each phase from `00_cross` to `50_desktop` is then archived as it completes. Check the free disk space
first: the first snapshot holds the whole tree, compressed.

`make snapshots` lists them, and needs a C compiler on your machine. To delete one:

```bash
make build BUILD_ARGS="--delete 20_selfhost"
```

## Narrowing a build

A **build plan** runs part of the build on the tree you have. This is the everyday way to rebuild what
you changed:

```bash
make build BUILD_ARGS="--phases 41_system,70_image --rebuild pv"
```

`--phases LIST`
:   Run only these phases.

`--steps LIST`
:   Run only these scripts of a script phase, each as `PHASE:script.sh`.

`--rebuild LIST`
:   Build these ports again although they are current.

`--plan`
:   Choose all three in a full-screen editor.

| You changed | Run |
|---|---|
| a file under `fs/` | `--phases 10_bootstrap,41_system,70_image --steps 10_bootstrap:000_file_system.sh` |
| one port | `--phases <phase>,70_image --rebuild <port>` |
| one program of the desktop | `--phases 50_desktop --rebuild <port>` |
| only the image | `--phases 70_image` |

To find the phase that lists a port:

```bash
grep -rlx pv script/phases/*/packages*
```

```text
script/phases/41_system/packages.d/cli.txt
```

`--port-jobs N`, from 1 to 8, builds several ports of a phase
[side by side](../../kdos/05-developer/build-system.md#building-a-package-phase-by-level).

## Step timings

`build/snapshots/timings.json` keeps how long each step took when it last did its work, and on which
machine. The book's [build times](../00-front/conventions.md#build-times-and-the-sbu) come from it. See
[Step timings](../../kdos/05-developer/build-system.md#step-timings).

## See also

- [Flags](../../kdos/05-developer/build-system.md#flags): every flag, and the exit statuses
- [Build plans](../../kdos/05-developer/build-system.md#build-plans): what a narrowed run does with snapshots
- [Rebuilding one thing](../../kdos/05-developer/developing.md#rebuilding-one-thing): the quick loop for each kind of change
- [Part II](../02-cross/intro.md): the first phase

<!-- book-nav -->
---

*Part I. Preparing, chapter 5.* Previous: [4. The build tree](build-tree.md) · [Contents](../README.md) · Next: [Part II. The cross toolchain](../02-cross/intro.md)
