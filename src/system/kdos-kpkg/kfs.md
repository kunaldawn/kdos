## About
kdos-kpkg is [kpkg]{.idx}, the package manager, as a package, so that an update can replace it. It
also installs `/usr/lib/kdos/etc-defaults`, which puts a package's new `/etc` defaults in place.

## Notes
- **kpkg is built twice, and both must compile the same files.** `10_bootstrap`'s `120_kpkg.sh` builds
  the first copy, which no package owns. This port takes it over. Both take every `.c` file here and
  in the libraries, so add a file and change nothing else.
- **`depends` names the programs it runs**, not libraries: kpkg links only the C library. `coreutils`
  and `gawk` are for `etc-defaults`.
- **`/etc/kpkg.conf` is shipped as a default** under `/usr/share/kdos/etc-default/`, or an update would
  overwrite an edited one. See [Files KDOS ships from fs/](../../../docs/kdos/03-architecture/packaging.md#files-kdos-ships-from-fs).
- **That default sets `FACETS` to `run`.** The value in the source file is for the build, which also
  installs headers and documentation.
- **Never write `/usr/etc` or `/usr/var` whole in `lint.c`.** kpkg refuses a program that holds either,
  and would refuse its own package.
