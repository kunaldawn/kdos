## About

KBackup is a backup program. You choose a set of folders and files, and it archives them into tar
archives, compressed or not. The archives can go to a local disk, a mounted drive or any
[KIO](../../../../docs/kdos/06-reference/glossary.md#kio) location such as `sftp:/`. KIO is KDE's
network-transparent file access, so a remote location is handled as a local folder is.

A selection, its target and its filters are saved as a profile. A profile is a `.kbp` file, and
the port installs the MIME type for it. A backup can be full, or it can take only what changed
since the last full one. To restore, you unpack the archives with [ark](#port-ark) or `tar`.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Core5Compat=ON` — Makes [qt6-qt5compat](#port-qt6-qt5compat)
  a requirement, so the build stops early if it is missing. Upstream looks for it without
  `REQUIRED` but links `Qt6::Core5Compat` unconditionally, so without the flag the configure
  succeeds and the link fails.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes [kdoctools](#port-kdoctools) a
  requirement too. It builds the handbook, and upstream looks for it as optional. Once it is
  required, a missing one stops the configure instead of leaving the handbook out.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

KBackup has no scheduler of its own. `kbackup --autobg <profile>` runs one profile without a
window. To back up on a schedule, you add a line to your user crontab that runs that command.
[cronie](#port-cronie) serves the crontab and [kcron](#port-kcron) edits it. KDOS's own backups
are `kdos backup` over restic and are not this program.

`update_xdg_mimetypes` in upstream's install does nothing under `DESTDIR`, the staging directory
a package is installed into while it is built. The package therefore carries only `kbackup.xml`,
and `kpkg` regenerates the shared MIME database on install (see
[Shared indexes](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes)).
