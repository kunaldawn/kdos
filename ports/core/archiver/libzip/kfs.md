## About
[libzip]{.idx} is a C library for ZIP archives, with the `zipcmp`, `zipmerge` and `ziptool` commands.
[ark](#port-ark), [imagemagick](#port-imagemagick), [libsigrok](#port-libsigrok), the emulators and
the CAD programs use it.

## Flags
- `-DENABLE_GNUTLS=OFF` — takes AES from OpenSSL and never from GnuTLS.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_OpenSSL=ON` — this and the three like it stop configure on a missing
  library; libzip would otherwise drop that compression or encryption with a warning.
- `-DDOCUMENTATION_FORMAT=man` — libzip otherwise picks a format by the tools it finds.
- `-DBUILD_REGRESS=OFF` — skips the regression tests.

## Notes
`zipcmp` calls `fts_open`, which musl does not have, so [musl-fts](#port-musl-fts) must stay in
`depends`.
