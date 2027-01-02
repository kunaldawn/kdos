## About
The Qt binding of [gpgme](#port-gpgme), released separately from it. [kleopatra](#port-kleopatra),
KMail's [messagelib](#port-messagelib), [kget](#port-kget) and
[isoimagewriter](#port-isoimagewriter) use it to sign, encrypt and verify.

## Flags
- `-DBUILD_WITH_QT5=OFF` — Upstream builds a Qt 5 library beside the Qt 6 one by default.

## Patches
- `release-tarball-version.patch` — Keeps `-unknown` out of the version when the build is from the release tarball and not from git, as in [gpgmepp](#port-gpgmepp).
