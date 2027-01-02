## About
The C++ binding of [gpgme](#port-gpgme), released separately from it. [poppler](#port-poppler) uses
it for signed PDFs. So do [libreoffice](#port-libreoffice), [kate](#port-kate), and
[kleopatra](#port-kleopatra) through [qgpgme](#port-qgpgme).

## Patches
- `release-tarball-version.patch` — Keeps `-unknown` out of the version in `gpgmepp.pc` when the build is from the release tarball and not from git.
