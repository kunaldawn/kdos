## About
Debian trixie's catalogue of applications, with icons. [kdos-discover](#port-kdos-discover) searches it, with no
network, for applications to install in a box.

## Notes
- The URL names a dated copy on `snapshot.debian.org`, because the live file changes. For a newer one, set
  `version` and both hashes, then run `ports/publish debian-dep11`.
- The icon directory must carry the catalogue's `Origin`, `debian-trixie-main`. Under another name the
  applications show a generic icon.
- `build.sh` unpacks the icons itself, because the archive has no top directory.
