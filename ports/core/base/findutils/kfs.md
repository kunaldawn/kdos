## About
GNU `find` and `xargs`. The package's `locate` and `updatedb` are deleted, because
[plocate](#port-plocate) provides those commands on KDOS; see
[Finding a file by name](../../../../docs/kdos/02-user-guide/administration.md#finding-a-file-by-name).

## Flags
- `--localstatedir=/var/lib/locate` — Where the deleted `updatedb` would keep its database.
  `build.sh` removes the directory again.

## Patches
- `updatedb-copyright-pipe.patch` — Adds a missing `|` to the rule that generates `updatedb`, in the
  `.am` and the `.in` file, so automake is not needed.

## Notes
Keep the `rm` and `rmdir` lines in step with what upstream installs. A `locate` left in the package
makes kpkg refuse plocate later, and `rmdir` stops the build when a new file is in `/usr/libexec` or
`man5`.
