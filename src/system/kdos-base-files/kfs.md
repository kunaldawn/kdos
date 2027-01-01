## About

kdos-base-files is the tree `fs/` as a package: the boot scripts, the defaults under `/etc`, and
what KDOS puts under `/usr` that no other port installs. `10_bootstrap` copies `fs/` into the root
before any package exists (see [The fs/ overlay](../../../docs/kfs/01-preparing/fs-overlay.md)).
This package, built in `41_system`, adopts the files under `/usr`. On an installed machine it is
how an update brings a new `rcS`, service script or `os-release` to a root that is updated in
place.

It installs two things:

| Part of `fs/` | Where the package puts it |
|---|---|
| `fs/usr` | At its own path |
| `fs/etc` | Under `/usr/share/kdos/etc-default/kdos-base-files/etc/`; the install hook places each file |

`/usr/share/kdos/etc-default/kdos-base-files/paths` lists every path of `fs/`. The hook compares it
with the list of the release before to delete what KDOS no longer ships.

## Notes

- **Nothing is shipped at its path under `/etc`.** kpkg replaces every file a package ships,
  whoever edited it. The hook runs `/usr/lib/kdos/etc-defaults`, from
  [kdos-kpkg](#port-kdos-kpkg), which replaces only a file nobody edited and leaves a new default
  beside an edited one. See
  [Files KDOS ships from fs/](../../../docs/kdos/03-architecture/packaging.md#files-kdos-ships-from-fs).
- **The hook does nothing in a build tree.** There `/etc` is `10_bootstrap`'s copy of `fs/etc`,
  changed by the image steps.
- **`fs` is a link to the tree's `fs/`, and the recipe hash follows it.** An edit to any file
  under `fs/` therefore rebuilds this port. The published ports tree carries `fs/` at its top, or
  the link would point at nothing on a machine that builds the port.
- **Raise `version` or `release` in each KDOS release that changes `fs/`.** A machine takes a
  package only when one of the two moved.
- **Some files are left out** (`OWN` in `build.sh`): the account files and `fstab`, which belong to
  the machine; `hostname` and `resolv.conf`, which name it; and `mtab`, a link the bootstrap makes.
  `root/` is a person's home, and `usr/lib64` is a link the bootstrap makes too.
- **Four files of `/etc/skel` are left out** (`THEMED`), because `kdos theme` writes them in the
  machine's accent. Shipped as defaults, each would look like an edit on every machine. The list
  must stay the one `src/system/kdos-tools/theme.c` writes under `/etc/skel`.
- **`build.sh` stops on a link under `fs/etc` or `fs/usr` it does not leave out,** since
  `etc-defaults` places files only.
- **Modes come from git,** which records only whether a file is executable. `udev` rules are always
  0644, as in the bootstrap step's own table.
- **`os-release` is stamped when it is installed.** An image has the commit and date it was built
  from in that file. The hook writes the same two lines from `/ports/TREE` before it compares.
