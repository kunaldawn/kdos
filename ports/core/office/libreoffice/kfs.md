## About
The office suite: Writer, Calc, Impress, Draw, Math and Base. It is the program that opens office
documents. It is not on the installation medium; the `everyday` group installs it.

## Flags
- `container=kdos-chroot` — The Makefile refuses to run as root without it.
- `PYTHON_CFLAGS=$(pkg-config --cflags python3-embed)` — Without this and `PYTHON_LIBS`, configure asks
  `distutils`, which Python no longer has.
- `--enable-pdfium` — Without it, the check of a PDF signature is insecure.
- `--without-java` — No Java, so no embedded Base database and no report builder.
- `--without-system-boost` — This and the other `--without-system-*` switches use the bundle's copy.
  LibreOffice accepts only the release of these that its `download.lst` names.
- `ENVCFLAGS=-D_LARGEFILE64_SOURCE` — The bundled CLucene needs it on musl.

## Patches
- `musl-libintl.patch` — Links `unotools` with `-lintl`.
- `musl-stacksize.patch` — Gives each thread a 1 MiB stack, because musl's 128 KiB overflows.
- `sfinae-probe-cxxflags.patch` — Corrects a probe that hands `$CFLAGS` to the C++ compiler, which stops configure.
- `externals-ldflags.patch` — Links six bundled libraries with the tree's `LDFLAGS`.

## Notes
- No tool writes the vendor bundle. Rebuild it by hand from `download.lst`; see
  [A bundle no tool writes](../../../../docs/kdos/05-developer/writing-ports.md#a-bundle-no-tool-writes).
- Do not touch `configure.ac`. A newer one regenerates `configure` and loses a patch.
- `build.sh` deletes `gid_Module_*`, which would be installed in `/`.
- The menu entries are absolute links that dangle in `$PKG`, where preflight cannot check them.
  `build.sh` removes each link before it copies the file, because toybox's `cp` follows it.
