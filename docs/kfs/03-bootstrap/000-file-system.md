# The file system

This step creates the directory tree of the new root in `build/fs`, then copies KDOS's own files from
`fs/` over it. It compiles nothing.

The script, `script/phases/10_bootstrap/000_file_system.sh`, has no mark and runs every time the
phase does. It is therefore written to run again over a tree that already has packages in it.

**Approximate build time:** less than 0.1 SBU

## The directory skeleton

Create the directories that later steps install into and that a running system expects:

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=17-22 pin=dad701630cf9 -->

Both `tmp` directories are mode `1777`, so that any account can write there but only a file's owner
can delete it. Podman unpacks image layers in `/var/tmp` as your own user.

## /var/run and /var/lock

Make the two older names links into `/run`:

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=36-45 pin=071a99762a4a -->

Some libraries have `/var/run/dbus/system_bus_socket` compiled in, while the bus listens on
`/run/dbus/system_bus_socket`. Without the link, those programs report that the bus is unreachable
while it is running.

`ln -sfT` does not replace a directory, so the script removes a real one first.

## Merged /usr

`/bin`, `/sbin`, `/lib` and `/lib64` are links into `/usr`:

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=56-59 pin=9eb925b3be84 -->

Keep the `-T`. On a second run, `ln` without it follows the existing link and creates a stray one
inside the target, such as `/usr/bin/bin`. No package owns that link, so nothing would remove it
before the image is made.

## Copying fs/

[`fs/`](../01-preparing/fs-overlay.md) holds the configuration and scripts that KDOS adds to the
system. On a tree with packages in it, a plain copy would delete accounts, keep files that `fs/` has
dropped, and keep old file modes. The script handles each of these.

### Accounts survive the copy

Packages add service accounts to `/etc/passwd`, `/etc/group` and `/etc/shadow`. Save every account
that `fs/` does not have:

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=71-81 pin=202e46a424dd -->

They are added back after the copy. Where both have an account, the line from `fs/` wins.

### Files gone from fs/ are removed

A copy never deletes, so the step keeps a [manifest]{.idx} of what `fs/` held, in
`/var/lib/kdos/fs-manifest`. Delete each listed file that `fs/` does not hold any more:

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=93-103 pin=ccd12b012d65 -->

Only files and links in the manifest are deleted. The step does not ask kpkg, so a file that a package
has since installed at such a path goes too.

### The copy

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=111-118 pin=77680c6ebbee -->

`fs/usr/lib64` is a link to `lib`, and `cp` cannot replace a real directory with a link. On a tree
whose `usr/lib64` is a directory, the script says so and goes on after a failed copy, whatever the
error was. Build such a tree again
[from empty](../../kdos/05-developer/developing.md#building-from-scratch). On every other tree a failed
copy stops the build.

### KDOS's licence text

The script then installs the repository's `LICENSE` as [`/usr/share/licenses/kdos/LICENSE`]{.idx}. The
packages of KDOS's own programs link to that file. Without it the links are broken, and the image's
`087_gates.sh` stops.

### Modes follow fs/

`cp` keeps the mode of a file that is already there. Set every file to 755 if it is executable in
`fs/`, and to 644 if not:

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=135-143 pin=c16a1118216e -->

Without this, a service script made executable in `fs/` would stay at 644, and `rcS` skips such a
script at boot.

### Modes and owners git cannot carry

git records only whether a file is executable. These paths need more, so the script sets them by name:

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=178-200 pin=ad17f2fc6f55 -->

- `/etc/shadow` is 600 and root's, because anyone who can read it has every password hash.
- [`/etc/polkit-1/rules.d`]{.idx} is root's. polkit trusts every rule it finds there, so a user who
  could write to the directory could grant themselves anything.
- `/etc/udev/rules.d/`, with everything in it, is root's. udev runs the commands in those rules as
  root.

The script reports a listed path that is missing from the tree.

### The manifest and the accounts are written

Last, write the new manifest and add the saved accounts back:

<!-- kfs:include script/phases/10_bootstrap/000_file_system.sh lines=202-218 pin=e4300e9cfca0 -->

## Running it on its own

After you change something under `fs/`, run this step, rebuild the package that carries `fs/`, and make
the image again:

```sh
make build BUILD_ARGS="--phases 10_bootstrap,41_system,70_image --steps 10_bootstrap:000_file_system.sh"
```

This is safe on a tree at any stage. [kdos-base-files](#port-kdos-base-files), in `41_system`, owns
what the step put under `/usr`, and carries the files of `/etc` as defaults for the machines it
updates.

## See also

- [The fs/ overlay](../01-preparing/fs-overlay.md): what `fs/` holds
- [Syncing fs/](../../kdos/05-developer/build-system.md#syncing-fs): the same rules from the build system's side

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 8.* Previous: [Part III. The bootstrap](intro.md) · [Contents](../README.md) · Next: [9. Linux API headers](010-linux-headers.md)
