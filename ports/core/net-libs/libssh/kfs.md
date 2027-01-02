## About

libssh is an SSH client and server library; it is not OpenSSH's code. [kio-extras](#port-kio-extras)
opens `sftp:/` locations with it. [wireshark](#port-wireshark), [remmina](#port-remmina),
[krdc](#port-krdc), [konsole](#port-konsole) and [nbdkit](#port-nbdkit) use it too.

## Flags

- `-DWITH_FIDO2=ON` — keys on a FIDO2 security key, through [libfido2](#port-libfido2); off by
  default.
- `-DWITH_NACL=OFF` — libnacl is not a port; OpenSSL does curve25519.
- `-DWITH_EXAMPLES=OFF` — the examples are built by default.
- `-DWITH_INTERNAL_DOC=OFF` — no Doxygen pages.

## Notes

Keep `-DFUZZ_TESTING=OFF`: the fuzzers turn on the `none` cipher, which encrypts nothing.
