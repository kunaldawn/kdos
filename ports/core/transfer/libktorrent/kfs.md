## About

LibKTorrent is the BitTorrent engine of [ktorrent](#port-ktorrent). It is a library, so it has no
window of its own. It does the work of the protocol:

- torrent and magnet-link parsing;
- the peer wire protocol with message stream encryption;
- the DHT and µTP;
- trackers over HTTP and UDP;
- web seeds;
- UPnP port mapping;
- piece selection;
- disk storage with preallocation.

KTorrent's interface and plugins sit on top of it. [kget](#port-kget)'s BitTorrent transfer
plugin is the one other program in the tree that links it.

## Flags

- `-D USE_CRYPTO_BACKEND=OpenSSL` — Does hashing and the encryption of peer connections through
  [openssl](#port-openssl). Upstream's `Auto` takes OpenSSL 3 when it finds it and falls back to
  libgcrypt without it. Naming the backend stops the configure if OpenSSL is missing, so the library
  never changes backend with what happens to be installed.
- `-D WITH_XFS=OFF` — Builds no XFS-specific preallocation. Preallocation reserves a file's disk
  space before the data arrives. With the option on, upstream looks for `xfs/xfs.h` from
  xfsprogs' development headers without saying whether it found it, and uses XFS's own
  reservation ioctl when it does. `posix_fallocate()` already reserves the space on XFS as on
  every other filesystem the kernel supports it on, so the switch only removes a silent
  dependency on which headers are present.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the translation catalogues under `po/`. The
  package-wide English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

musl, the C library KDOS uses, has no separate 64-bit file functions (`fopen64`, `fseeko64`,
`mmap64` and the rest), so the configure's checks for them fail. That is expected. The code falls
back to the plain calls, and `off_t` is 64 bits wide on musl, so files over 2 GiB work.

[boost](#port-boost) is a header-only requirement: the configure asks for Boost's own CMake
package, and µTP uses its `circular_buffer`. [gmp](#port-gmp) does the Diffie-Hellman arithmetic
of the encrypted handshake.

The library opens listening sockets for peers, the DHT and µTP only when an application starts a
torrent session.

The `ktcli` example is built with the library and not installed.
