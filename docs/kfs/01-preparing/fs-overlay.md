# The fs/ overlay

Packages install most of a KDOS system. Some 280 files come from no package: the boot scripts, the
accounts, the shell profile, the firewall rules, the desktop's defaults. They are kept under `fs/`,
laid out as in the finished root, so `fs/etc/inittab` becomes `/etc/inittab`.

The first step of `10_bootstrap`, `000_file_system.sh`, copies them into `build/fs`.

## What fs/ holds

| Under `fs/` | What it is |
|:--|:--|
| `etc/inittab`, `etc/init.d/`, `etc/service.disabled/` | What sysvinit reads, the numbered boot scripts [`rcS`](../../kdos/06-reference/glossary.md#rcs) runs, and the names of those that must not start |
| `etc/passwd`, `etc/group`, [`etc/shadow`]{.idx term="shadow"} | The accounts every machine has |
| `etc/profile`, `etc/bash.bashrc`, `etc/profile.d/` | The shell's startup files |
| `etc/fstab`, `etc/hostname`, `etc/hosts`, `etc/nsswitch.conf`, `etc/resolv.conf` | Mounts and names |
| `etc/nftables.conf`, `etc/nftables.d/` | The firewall |
| `etc/kdos/` | KDOS's own settings, the per-user services in `user-services/`, the timer tables and the trusted keys |
| the rest of `etc/` | Settings for udev, udisks, polkit, PipeWire, ALSA, SDDM, NetworkManager, turnstile and others |
| `etc/skel/`, `root/` | What a new home directory starts with, and root's own shell files |
| `usr/local/` | KDOS's scripts that belong to no [port](../17-appendices/glossary.md#port), such as `kdos-dm`, which starts the login screen, and `kdos-session-wrapper`, which starts the desktop session |
| `usr/lib/` | The kernel settings in `sysctl.d/`, and the turnstile backend that runs per-user services |
| `usr/share/kdos/` | The boot menu's pictures, the logo, and the desktop's default settings: `xdg/`, with `xdg-live/` for the live medium and `xdg-vm/` for a virtual machine. `data-live/` holds the live session's own desktop entries, and `shared-data` lists the directories that both [slots](../../kdos/06-reference/glossary.md#root-slot) of an installed disk share |
| the rest of `usr/share/` | Shell completions, KDOS's desktop entries, the GSettings override and the firmware-update remote |
| `usr/lib64`, `etc/mtab` | Links, to `lib` and to `../proc/self/mounts` |

To list all of it:

```bash
find fs -type f -o -type l | sort
```

## What the copy does with it

The step runs every time `10_bootstrap` runs, over a tree that packages have already filled. Four
things follow for an edit to `fs/`:

- **Accounts are merged.** An entry in `fs/etc/passwd`, `group` or `shadow` wins over the tree's entry
  of the same name. An account that only the tree has, added by a package, stays.
- **Deletions carry over.** A file you delete from `fs/` is deleted from the tree on the next run. The
  step records what it placed in `/var/lib/kdos/fs-manifest`.
- **Modes are reset.** A file is 755 if it is executable in the repository, and 644 if not. A file that
  needs another mode or owner, such as `/etc/shadow` at 600, needs a line in the table in the step.
- **The `lib64` link needs an empty tree.** It cannot replace a directory, so a tree with a real
  `/usr/lib64` keeps it until you [build from nothing](build-tree.md#starting-from-nothing).

[The file system](../03-bootstrap/000-file-system.md#copying-fs) goes through the script.

## Running the step on its own

After a change under `fs/`, copy it into the existing tree and make a new image:

```bash
make build BUILD_ARGS="--phases 10_bootstrap,41_system,70_image --steps 10_bootstrap:000_file_system.sh"
```

`41_system` is there to rebuild [kdos-base-files](#port-kdos-base-files), the package that carries
`fs/` to installed machines. [Narrowing a build](kdosbuild.md#narrowing-a-build) explains the flags.

## What does not belong in fs/

- **A file that a package installs.** The copy writes over it, and deleting it from `fs/` later deletes
  the package's file too. Put the configuration of a port in the port.
- **`fs/etc/X11/`.** It must never exist; see
  [No Xorg server](../../kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out).
- **Anything for systemd.** Services are started by the scripts in `fs/etc/init.d/`; see
  [No systemd](../../kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager).
- **Another link, or a file outside `etc/`, `usr/` and `root/`.** `kdos-base-files` stops on either.

## See also

- [The file system](../03-bootstrap/000-file-system.md): the script, line by line
- [Syncing fs/](../../kdos/05-developer/build-system.md#syncing-fs): the same step in the KDOS book
- [Boot and init](../../kdos/03-architecture/boot-and-init.md): what the scripts in `fs/etc/init.d/` do

<!-- book-nav -->
---

*Part I. Preparing, chapter 3.* Previous: [2. Sources and the archive](sources.md) · [Contents](../README.md) · Next: [4. The build tree](build-tree.md)
