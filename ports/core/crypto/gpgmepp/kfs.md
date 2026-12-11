## About

GpgME++ lets C++ programs use [gpgme](#port-gpgme), the library for working with GnuPG. It is a
binding: key, context and operation classes laid over gpgme's C API. It is released separately
from GPGME.

In KDOS these ports use it:

- [poppler](#port-poppler), for signed PDFs;
- [libreoffice](#port-libreoffice), [kate](#port-kate) and [ledger](#port-ledger);
- [kleopatra](#port-kleopatra) and its libraries, directly and through [qgpgme](#port-qgpgme).

## Flags

- `-DENABLE_SHARED=ON`, `-DENABLE_STATIC=OFF` — Build the shared library only. These are the
  project's own switches, and both values are upstream's defaults.

## Patches

- `release-tarball-version.patch` — Stops a build from the release tarball adding `-unknown` to its version. In `cmake/modules/G10GetFullVersion.cmake`, a build with no `.git` directory never runs `git describe`, so the commit count it reads stays undefined, and the original test treats undefined the same as an empty answer and appends `-unknown` to the version. The patch separates the two cases: undefined leaves the version as it is, and only an empty answer from `git describe` still adds `-unknown`. The full version is written into `gpgmepp.pc`, so without the patch a build from the release tarball installs a pkg-config file that says `Version: <version>-unknown`.
