# The fs/ overlay

Read this chapter before you add or change a file under `fs/`. It says what is in `fs/`, what the
build does with it, and what does not belong there.

Packages install most of a KDOS root, the directory tree the system runs from. Some 260 files and
links come from no upstream and from no program's own port: the boot scripts, the account databases, the shell profile, the
skeleton of a new user's home, the firewall rules, the desktop's default settings. These are kept
in the repository under `fs/`, laid out as they sit in the root.

The build copies them into `build/fs`, the root being built. The copy is the first step of
`10_bootstrap`, a script named `000_file_system.sh`. (`10_bootstrap` is a
[*phase*](../17-appendices/glossary.md#phase), one stage of the build.)

## What fs/ holds

`fs/` mirrors the root filesystem. A file at `fs/etc/inittab` becomes `/etc/inittab` in the root,
and one at `fs/usr/local/sbin/kdos-dm` becomes `/usr/local/sbin/kdos-dm`. The main areas are:

`fs/etc/`
:   The system's own configuration:

    - `inittab`, which sysvinit reads. sysvinit is the first program the kernel starts.
    - The boot scripts under `init.d/`. These are numbered scripts that
      [`rcS`](../../kdos/06-reference/glossary.md#rcs), the script that brings the system up,
      runs in order at boot, one per service or boot task. `service.disabled/` names those that
      must not start.
    - `passwd`, `group` and [`shadow`]{.idx}, with the accounts every machine has. `shadow` is the
      file that holds the password hashes.
    - The shell's startup files: `profile`, `bash.bashrc` and `profile.d/`.
    - `fstab`, `hostname`, `hosts`, `nsswitch.conf` and `resolv.conf`.
    - The firewall, in `nftables.conf` and `nftables.d/`.
    - KDOS's own settings under `kdos/`, such as `xkb.conf` and `zram.conf`. The per-user
      services are under `kdos/user-services/`, and the directories of trusted signing keys are
      under `kdos/keys/`.
    - Configuration for udev (the device manager), polkit (which authorises privileged
      actions), PipeWire and ALSA (sound), SDDM (the login screen, in `sddm.conf.d/`),
      [turnstile](../../kdos/06-reference/glossary.md#turnstile) and the XDG menus and autostart
      entries.

`fs/etc/skel/`
:   The skeleton of a user's home directory. It is copied into each home when the image phase
    creates the users. `fs/root/` holds root's own `.bashrc` and `.bash_profile`.

`fs/usr/local/`
:   KDOS's own scripts that belong to no [*port*](../17-appendices/glossary.md#port):

    - `sbin/kdos-dm` starts the display manager, SDDM, on tty1, the first text console. A
      display manager is the program that shows the login screen and starts your desktop.
      `kdos-dm` falls back to a password prompt on tty1 when SDDM cannot run.
    - `bin/kdos-session-wrapper` is the command SDDM starts the Plasma session, the desktop,
      through.
    - Three helpers sit beside it. `kdos-openarchive` unpacks an archive no desktop application
      opens. `kdos-updatedb` rebuilds a user's own file-name index. `xdg-terminal-exec` opens a
      command in Konsole, the desktop's terminal.
    - Under `lib/kdos/` are three more files. `session-common.sh` holds the shell functions the
      wrapper and Plasma's environment script share. `timers.sh` is the one parser of every timer
      table, the system's under `/etc/kdos/timers.d/` and each user's. A timer table lists
      commands to run on a schedule. `user-timers` runs a user's own timers.

`fs/usr/share/`
:   Data files:

    - Under `kdos/`: the boot menu's pictures (`boot/`), the logo, and the desktop's default
      settings. The default settings are the files under `xdg/`, with extra layers for the live
      medium (`xdg-live/`) and for a virtual machine (`xdg-vm/`). The live medium is the USB
      stick or disc image KDOS boots from. `data-live/` holds desktop entries that take the
      place of the image's own in the live session alone. A desktop entry is a `.desktop` file
      that describes an application to the menu.
    - The GSettings override in `glib-2.0/schemas/`.
    - Bash completion, which fills in a command's arguments when you press Tab, for `kdos`,
      `kdos-appbox`, `kdos-bootctl`, `kdos-box`, `kinstall`, `kpkg` and `ksvc`. A startup file,
      `startup/ksvc.bash`, gives `service` the same completion as `ksvc`.
    - The desktop entries of KDOS's own tools under `applications/`, and the menu folder for
      applications that run in a [*box*](../17-appendices/glossary.md#box) under
      `desktop-directories/`.
    - The firmware-update remote under `fwupd/remotes.d/`. A remote is a source fwupd, the
      firmware updater, reads its list of firmware from.

`fs/usr/lib64`
:   A symbolic link to `lib`. A symbolic link is a file that points at another path. This one
    gives the root one library directory: anything that installs into `/usr/lib64` lands in
    `/usr/lib`.

`fs/etc/mtab`
:   A symbolic link to `../proc/self/mounts`, the kernel's list of mounts. It is there for the
    programs that read or write `/etc/mtab`: lvm2's `lvextend -r` and `mount.nfs4` fail without
    it. See
    [Mount points that must be right](../../kdos/03-architecture/boot-and-init.md#mount-points-that-must-be-right).

To see the whole of it, list it from the top of the repository on your machine. This command
prints every file and link under `fs/`, sorted by path:

```bash
find fs -type f -o -type l | sort
```

## What the copy does with it

`000_file_system.sh` copies `fs/` into the root on every run of `10_bootstrap`. It keeps no
"already done" marker, so an edit to `fs/` reaches the tree the next time the
[*step*](../17-appendices/glossary.md#step) runs. "The tree" here is the root being built,
`build/fs`.

The step runs over a tree that packages have already filled, so the copy is more than a `cp -r`.
Four things follow for whoever edits `fs/`:

- **Accounts are merged.** An account in `fs/etc/passwd`, `group` or `shadow` always wins over
  the tree's entry of the same name. An account only the tree has, one a package's install hook
  added, survives the copy. An install hook is a script a package runs when it is installed.
- **Deletions carry over.** A file deleted from `fs/` is deleted from the tree on the next run.
  The step can do this because it keeps a manifest, a list of what `fs/` provided, in
  `/var/lib/kdos/fs-manifest`. Only files and links the manifest names are removed, never a
  directory.
- **Modes are reset.** A file's mode is its set of permission bits. Every regular file from `fs/`
  ends up 755 when it is executable in the repository and 644 when it is not. git carries no
  other mode and no owner. A path that needs one, such as `/etc/shadow` at 600 or the polkit and
  udev rules owned by root, is listed in a table inside the step.
- **The `lib64` link needs an empty tree.** The link `fs/usr/lib64` cannot replace a real
  directory, so a tree whose `/usr/lib64` is still a directory keeps it until it is next built
  from empty.

Each of these is shown line by line, with what goes wrong without it, in
[The file system](../03-bootstrap/000-file-system.md#copying-fs), the chapter on that step.

## Running the step on its own

After changing anything under `fs/`, you can copy it into an existing tree and rebuild the image
without re-running the rest of the bootstrap. You do that with a build plan, which runs only
part of the build on the tree already in place. From the top of the repository on your machine:

```bash
make build BUILD_ARGS="--phases 10_bootstrap,41_system,70_image --steps 10_bootstrap:000_file_system.sh"
```

`--phases` runs only the three phases named. `--steps` limits `10_bootstrap` to this one script.
`41_system` rebuilds [kdos-base-files](#port-kdos-base-files), the package that carries `fs/` to
machines updated by packages, and the image phase runs whole.
[Narrowing a build](kdosbuild.md#narrowing-a-build) explains both.

## What does not belong in fs/

`fs/` holds what no other package installs. A few rules follow from how the copy works and from the
system's own principles:

- **No file a package installs.** The copy writes over whatever is at a path. A file both in
  `fs/` and in a package ends up as `fs/`'s copy the next time the step runs, while the package
  database still records the package's. Deleting such a file from `fs/` later deletes it from the
  tree too, package or not, because the manifest named it. Configuration a port installs belongs
  in its port.
- **No `fs/etc/X11/`.** KDOS has no X server on its login path, and the directory must never exist;
  see [No Xorg server](../../kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out).
- **Nothing for systemd.** No unit files and no `systemd-*` configuration; services are started by
  the scripts in `fs/etc/init.d/`. See [No systemd](../../kdos/01-philosophy/principles.md#no-systemd).
- **No link under `fs/etc` or `fs/usr`.** The package places files only, and its build stops on a
  link. `etc/mtab` and `usr/lib64`, which the bootstrap makes, are the two exceptions.
- **No mode or owner git cannot carry,** unless it is added to the step's table as well. Without
  that entry the copy sets the file to 755 or 644.

## See also

- [Syncing fs/](../../kdos/05-developer/build-system.md#syncing-fs): the same step in the KDOS book, with the home directories the image phase makes from `/etc/skel`
- [The file system](../03-bootstrap/000-file-system.md): `000_file_system.sh` line by line, the copy of `fs/` included
- [The build tree](build-tree.md): where `build/fs` sits among the build's other directories
- [Boot and init](../../kdos/03-architecture/boot-and-init.md): what the scripts in `fs/etc/init.d/` do at boot

<!-- book-nav -->
---

*Part I. Preparing, chapter 3.* Previous: [2. Sources and the archive](sources.md) · [Contents](../README.md) · Next: [4. The build tree](build-tree.md)
