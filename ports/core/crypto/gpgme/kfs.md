## About
The C library through which programs use GnuPG. Mail and chat clients and the container tools link
it. [gpgmepp](#port-gpgmepp) and [qgpgme](#port-qgpgme) are its C++ and Qt bindings.

## Flags
- `--disable-linux-getdents` — The Linux-only way to close inherited files uses `ino64_t` and
  `off64_t`, which do not compile against musl.
- `--disable-gpg-test` — Do not build the test programs, which a plain `make` would.
