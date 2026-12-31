# The file system

This step creates the directory tree that the rest of the build fills in. It is the first
step of the bootstrap, and it compiles nothing.

The script is `script/phases/10_bootstrap/000_file_system.sh`. It works on `build/fs`, the directory
that becomes the root (`/`) of the new system, and does four things:

- It lays out the directories of the new root.
- It makes `/bin`, `/sbin`, `/lib` and `/lib64` links into `/usr`. A link here is a symbolic link:
  a small file that points at another path, so opening the link opens what it points at.
- It makes `/var/run` and `/var/lock` links into `/run`.
- It copies the repository's `fs/` overlay over the result. The overlay is the set of files KDOS
  adds to the system directly.

Every other step of the bootstrap leaves a mark when it finishes. A mark is an empty file, and a
step that finds its own mark skips its work on the next run. This step has no mark and runs every
time the bootstrap [*phase*](../17-appendices/glossary.md#phase) runs. The copy is therefore
written to be repeated on a tree that already has packages in it.

This page goes through the script in order and says what each part guarantees.

**Approximate build time:** less than 0.1 SBU

The [*SBU*](../17-appendices/glossary.md#sbu) is the unit this book gives every build time in.

## The directory skeleton

The script starts by creating the directories:

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=17-22 pin=dad701630cf9 -->

These are the directories every later step installs into, or that the running system expects to
find:

- the kernel's mount points (`dev`, `proc`, `sys`, `run`), a mount point being a directory on
  which a file system is attached;
- `/usr` and its usual subdirectories;
- `/var` with its state, log and temporary directories.

`/var/empty` stays empty and belongs to no package. It is the directory a program names when it
needs one that holds nothing. One example is the build context `kdos-appbox` gives podman for a
box image. `kdos-appbox` is the program that starts an application in a
[*box*](../17-appendices/glossary.md#box), podman is the container tool it runs to do so, and a
build context is the directory an image build may read files from.

`/tmp` and `/var/tmp` are mode `1777`. That mode makes a directory world-writable with the sticky
bit set, so any account can create files there and only a file's owner can remove it. `/var/tmp`
must be writable by the desktop user because rootless podman and skopeo stage pulled image layers
in it. Rootless means run by an ordinary account, without root's privileges.

## /var/run and /var/lock

Some programs look for run-time files under `/var/run` and others under `/run`. This part of the
script makes both names lead to the same place:

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=36-45 pin=071a99762a4a -->

`/var/run` is a link to `../run`, and `/var/lock` to `../run/lock`.

The link matters because libraries built with upstream's defaults still have the older path
compiled in. The system bus, the channel through which programs talk to system services, shows
the problem. A client reaches the bus through a socket, a special file that two programs connect
through, and the two sides name it differently:

- basu, the sd-bus library KDOS uses, defaults to `/var/run/dbus/system_bus_socket`.
- `dbus-daemon`, the program that runs the bus, listens on `/run/dbus/system_bus_socket`.

With the link, both names reach the same socket, and every client of the system bus finds it. If
`/var/run` were a real directory, every such client would report the bus unreachable while the
daemon was running.

`ln -sfT` refuses to replace a directory, so the script first removes a real `/var/run` or
`/var/lock` left in the tree. `build/fs` is a build tree, never a running system, so no runtime
state is lost by that.

## Merged /usr

A merged `/usr` means the programs and libraries live in one place, under `/usr`, and the older
top-level names point there. The script changes into `build/fs` for these four links, so each
target is relative to the root:

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=56-59 pin=9eb925b3be84 -->

The four top-level names are links into `/usr`. There is one `bin`, one `sbin` and one library
directory, and a path such as `/bin/sh` or `/lib/ld-musl-x86_64.so.1` resolves to the file under
`/usr`. `/lib64` points at `usr/lib64`, which the `fs/` copy below makes a link to `lib`.

The `-T` on each `ln` matters on the second run. Without it, `ln` follows the link that is already
there and creates the new one inside its target, as `/usr/bin/bin` or `/usr/lib/lib`. Such a link
dangles, meaning it points at nothing, and no package owns it. The orphan sweep is the image
phase's step that removes installed packages this tree does not build. It works from the database of
[*kpkg*](../17-appendices/glossary.md#kpkg), the package manager, so it steps over the link, and
the link would ship.

A second run is ordinary: every pass of the bootstrap phase runs this step, and a narrow build
runs it alone to bring a change under `fs/` into the tree.

## Copying fs/

The rest of the script copies `fs/` into the root. `fs/` holds the files KDOS adds to the system
directly: configuration and scripts that belong to no [*port*](../17-appendices/glossary.md#port).
[The fs/ overlay](../01-preparing/fs-overlay.md) describes what is in it.

A plain `cp -r` would be enough on an empty tree. On a tree with packages in it, a plain copy would
do three kinds of damage:

- it would delete accounts;
- it would keep files `fs/` has dropped;
- it would keep stale modes (a mode is a file's permission bits).

The copy is therefore surrounded by the work below, in the order the script does it.

### Accounts survive the copy

Before copying, the script sets aside the accounts that packages have added:

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=71-81 pin=202e46a424dd -->

The three account files are `/etc/passwd`, `/etc/group` and `/etc/shadow`. Install hooks of the
package phases add service accounts to them, such as `polkitd` and `geoclue`, long after this step
first runs. Copying `fs/` over the files would delete those accounts.

Each line of an account file starts with the account's name. Before the copy, `awk` saves every
line of the tree's file whose name is not in `fs/`'s file. The lines are appended back after the
copy. Entries in `fs/` win, and entries that exist only in the
tree survive.

### Files gone from fs/ are removed

Next the script deletes what `fs/` once provided and has since dropped:

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=93-103 pin=ccd12b012d65 -->

A copy overwrites but never deletes, so a file removed from `fs/` would stay in the tree for good.
To prevent that, the step keeps a [manifest]{.idx}, a list of what `fs/` provided, in
`/var/lib/kdos/fs-manifest`. On the next run it deletes every path in the old manifest that `fs/`
does not provide now.

Only regular files and links are removed, and only paths the old manifest lists. The sweep does
not look at kpkg's database, so a listed path that `fs/` has dropped is removed even when a package
has since installed its own file there. The manifest is rewritten after the copy, from `fs/`
itself.

A link that is in `fs/` counts as provided even when its target resolves to nothing inside `fs/`.
`etc/mtab` is such a link: it points into `/proc`, which `fs/` does not hold. `usr/lib64` is a
link too, and counts the same way.

### The copy

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=111-118 pin=77680c6ebbee -->

This is the copy itself. One path in it needs special care:

- `fs/usr/lib64` is a link to `lib`.
- `cp` cannot replace a real directory with a link. On a tree whose `usr/lib64` is still a
  directory, that one path fails to copy.

The step reports the directory before the copy and lets the copy fail without stopping. The link
reaches the tree when it is next built from empty.

That allowance covers the whole `cp`, so on such a tree any other copy failure passes too. On a
tree where `usr/lib64` is already the link, any copy failure stops the build.

### KDOS's licence text

After the copy, the script installs the repository's `LICENSE` as
[`/usr/share/licenses/kdos/LICENSE`]{.idx}. That file is the MIT text of everything KDOS wrote.

kpkg builds every package of our own with `/usr/share/licenses/<name>/LICENSE` as a link to
`../kdos/LICENSE` (see
[What kpkg does around build.sh](../../kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh)).
The text therefore has to be on the tree before the first such package, and on every image built
from it. Without it each of those links dangles, and the image's `087_gates.sh` stops on them.
`087_gates.sh` is the step of the image phase that runs the checks an image must pass.

No package owns the text, and `testing/unowned.py` subtracts it. That script is the check that
lists files in a built root that no package and no `fs/` path provides.

### Modes follow fs/

A file's mode in the tree has to match its mode in `fs/`. This loop makes sure it does:

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=135-143 pin=c16a1118216e -->

`cp` keeps the mode of a file that already exists at the destination. Without this loop, a file
made executable in `fs/` would stay non-executable in a tree synced before. That breaks things
quietly: the boot script `rcS` skips any service script that is not executable.

The loop sets every regular file from `fs/` to 755 when it is executable in the repository and 644
otherwise. Mode 755 lets everyone read and run the file, 644 lets everyone read it, and in both
only the owner can write. Those are the modes `cp` gives a new file under this build's umask, the
setting that decides which permissions a new file gets. A first copy and a later one therefore
agree.

### Modes and owners git cannot carry

A few paths need a mode or an owner that the loop above cannot give them. The script sets those by
name:

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=178-200 pin=ad17f2fc6f55 -->

git records whether a file is executable and nothing else: no narrower mode and no owner. The loop
above therefore gives every non-executable file 644, and a file in the tree belongs to whoever ran
the build. For three paths that is a hole:

- `/etc/shadow` at 644 would let every account read every password hash. It is 600, which only
  its owner can read and write, and it is owned by root. `unix_chkpwd` is the setuid helper PAM
  calls for a process that is not root, such as the lock screen. PAM is the library programs use
  to check a password, and a setuid program runs with the rights of the file's owner. The helper
  exists so that nothing else opens this file, and a readable shadow file would undo it.
- [`/etc/polkit-1/rules.d`]{.idx} and `50-kdos.rules` in it are root's. polkitd is the service
  that decides whether an ordinary user's program may do a privileged thing. It reads every rule
  it finds there without checking ownership. A directory the desktop user could write would let
  that user grant themselves anything.
- `/etc/udev/rules.d/` and everything under it is root's, directories 755 and files 644. udevd is
  the service that reacts when a device appears or goes. A rule's `RUN+=` names a command, and
  udevd runs every `RUN+=` of every rule as root, with no ownership check. A writable rules
  directory would therefore be root for the desktop user on the next device event. The trailing
  `/` means the directory and all it holds, because ports install rules there long after this
  step runs.

When the tree does not have a path in the list, the script reports it rather than skipping it
silently.

### The manifest and the accounts are written

The script finishes by writing down what it copied and putting the saved accounts back:

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=202-218 pin=e4300e9cfca0 -->

The manifest lists every file and link in `fs/`, sorted. It is built with POSIX `find` and `sed`
because the step runs on the container's userland, not the tree's. In other words, the tools it
calls are the build container's, so the script uses only options the POSIX standard defines.

Last, the step appends the saved account lines, prints how many it kept and whose they are, and
removes the temporary directory.

## Running it on its own

This step is how a change under `fs/` reaches `build/fs`, on a tree at any stage of the build. The
narrow form runs it, rebuilds the package that carries `fs/`, and repacks the image:

```sh
make build BUILD_ARGS="--phases 10_bootstrap,41_system,70_image --steps 10_bootstrap:000_file_system.sh"
```

The command runs three phases. Within `10_bootstrap` it runs this step alone. `41_system` rebuilds
[kdos-base-files](#port-kdos-base-files), whose recipe hash follows `fs/`, and `70_image` makes the
image.

The step has no mark to consult, so naming it is enough. `KDOS_REPLAY`, the variable that tells a
named step to ignore its mark, makes no difference to it.

`kdos-base-files` in `41_system` takes ownership of what this step put under `/usr`, and ships the
files of `/etc` as defaults for a machine it updates. No later phase copies `fs/` again, though `70_image` builds the home directories from the
`/etc/skel` this step copies. See
[Syncing fs/](../../kdos/05-developer/build-system.md#syncing-fs).

## See also

- [Part III](intro.md): the bootstrap, its marks and its steps
- [The fs/ overlay](../01-preparing/fs-overlay.md): what `fs/` holds
- [Mount points that must be right](../../kdos/03-architecture/boot-and-init.md#mount-points-that-must-be-right): `/tmp` and `/var/run` on the running system
- [Syncing fs/](../../kdos/05-developer/build-system.md#syncing-fs): the same rules from the build system's side
- [Packaging](../../kdos/03-architecture/packaging.md#who-owns-a-file): why an unowned path is adopted by the package that installs it

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 8.* Previous: [Part III. The bootstrap](intro.md) · [Contents](../README.md) · Next: [9. Linux API headers](010-linux-headers.md)
