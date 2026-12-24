## About
socat is a relay: you name two endpoints, and it copies bytes between them in both directions. An
endpoint can be of almost any kind: TCP and UDP sockets, UNIX sockets, TLS connections, files,
pipes, ttys and programs it starts. socat calls each kind an address type.

KDOS builds it with two optional libraries. readline gives it the interactive `READLINE` address,
and OpenSSL gives it the `OPENSSL` and `OPENSSL-LISTEN` addresses.

## Flags
- `--enable-readline` — includes the `READLINE` address type. It is socat's default, but
  configure drops the feature without an error when its probe for a usable readline fails. For
  that reason `build.sh` then checks `config.h` for `WITH_READLINE 1` and stops the build if the
  feature is missing.
- `--enable-openssl` — includes the TLS address types. Like readline, it is on by default and
  quietly dropped when OpenSSL's headers or libraries are not found. The `grep` for
  `WITH_OPENSSL 1` in `config.h` turns that into a build failure.
- `--disable-libwrap` — builds without TCP wrappers access control (`tcpd.h`, `libwrap`). The tree
  has no TCP wrappers port.

## Patches
- `openssl4.patch` — In `xio-openssl.c`, read an iPAddress subject-alternative-name's bytes and length through `ASN1_STRING_get0_data()` and `ASN1_STRING_length()` instead of the structure's `data` and `length` fields: OpenSSL 4 makes `ASN1_STRING` opaque, meaning its fields are hidden from code outside OpenSSL, and the accessors exist in every OpenSSL from 1.1.0.
