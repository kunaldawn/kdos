## About
kdos-base-files is the tree `fs/` as a package: the boot scripts, the defaults of `/etc`, and what
KDOS puts under `/usr` that no other port installs. Through it an update brings them to an installed
machine. See [Files KDOS ships from fs/](../../../docs/kdos/03-architecture/packaging.md#files-kdos-ships-from-fs).

## Notes
- **Raise `version` or `release` in every KDOS release that changes `fs/`.** A machine takes a package
  only when one of them moved.
- **Ship nothing at its `/etc` path.** kpkg replaces a package's files, whoever edited them.
  The install hook places the defaults.
- **`fs` is a link to the tree's `fs/`, and the recipe hash follows it.** The published ports tree must
  carry `fs/` at its top, or the link points at nothing.
- **`OWN` in `build.sh` lists the files that belong to the machine**, such as `fstab`. They are left out.
- **`THEMED` lists the files `kdos theme` writes in `/etc/skel`**, the same ones as
  `src/system/kdos-tools/theme.c`. One not listed looks edited on every machine.
- **Add no link under `fs/etc` or `fs/usr`.** The build stops on it: the hook places files only.
- **Git keeps only whether a file is executable.** Every other mode is 0644.
