## About

kdos-kpkg is [kpkg]{.idx}, KDOS's package manager, as a package. It installs
`/usr/bin/kpkg`, the four links that are its other names, and
`/usr/lib/kdos/etc-defaults`, the helper that puts a package's new `/etc` defaults in place.

kpkg is built twice. `10_bootstrap`'s `120_kpkg.sh` compiles the same sources with the cross
compiler, because nothing can read a recipe before kpkg exists. That copy belongs to no package.
`41_system` builds this port and adopts the file (see
[Who owns a file](../../../docs/kdos/03-architecture/packaging.md#who-owns-a-file)), so the image
and the binhost carry a kpkg an update can replace.

An update installs this package before every other but musl, so each later package goes in with the
kpkg of its own release.

## Notes

- **The two builds must compile the same sources.** Both take every `.c` file of this directory,
  `libkbase`, `libkpkg`, `libksig` and Monocypher by glob. A file added to one is then in the
  other.
- **`depends` names what kpkg runs.** It is C and links only the C library, but it runs `bash` for
  a recipe's `build.sh` and for a `postinstall.sh`, `tar`, `xz` and `zstd` for a package, and
  `curl` for a download. `coreutils` and `gawk` are for `etc-defaults`.
- **`/etc/kpkg.conf` is not in the package at that path.** kpkg replaces every file a package
  ships, whoever edited it, so the package ships the file as a default under
  `/usr/share/kdos/etc-default/kdos-kpkg/`, and `postinstall.sh` runs `etc-defaults` to place it.
  See [Files KDOS ships from fs/](../../../docs/kdos/03-architecture/packaging.md#files-kdos-ships-from-fs).
- **The default sets `FACETS` to `run`,** the value an image's `/etc/kpkg.conf` has. The source
  file's own value is for the build, which installs headers and documentation too.
- **`lint.c` puts together the path names it refuses at run time.** kpkg refuses a binary holding
  `/usr/etc` or `/usr/var`, and this port is a binary kpkg packages. Written whole in the source,
  the two strings would make kpkg refuse its own package.
