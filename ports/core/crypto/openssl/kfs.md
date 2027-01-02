## About
The TLS and cryptography library that most of the tree links. This is OpenSSL 4. A program that
cannot use it loads the 3.5 runtime from [openssl3](#port-openssl3). The [linux](#port-linux) port
makes its module-signing key with the `openssl` program.

## Flags
- `export CFLAGS="${CFLAGS/-O2/-O3}"` — OpenSSL's own level is `-O3`, and an exported `CFLAGS`
  replaces its flags whole.
- `--openssldir=/etc/ssl` — Read the roots that `ca-certificates` writes to `/etc/ssl/cert.pem`.
- `enable-ec_nistp_64_gcc_128` — The fast NIST curves, off by default.
- `enable-ktls`, `zlib` — Kernel TLS and zlib compression, both off by default.
- `no-mdc2`, `no-ec2m`, `no-sm2`, `no-sm4` — Leave out MDC-2, binary-field curves, SM2 and SM4.
- `MANSUFFIX=ssl` — Name the pages `passwd.1ssl` and so on. Without the suffix they collide with other
  packages' pages.
- `install_sw`, `install_ssldirs`, `install_man_docs` — Everything `make install` does but the HTML
  manual.

## Notes
Keep the switches the same in [openssl3](#port-openssl3), [qt5-qtbase](#port-qt5-qtbase),
[qca-qt5](#port-qca-qt5) and [mumble](#port-mumble), which configure the 3.5 release with this list.
`legacy.so` belongs to this port only: openssl3 has its legacy provider inside the library.
