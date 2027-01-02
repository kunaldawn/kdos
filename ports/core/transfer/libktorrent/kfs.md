## About

LibKTorrent is the BitTorrent engine of [ktorrent](#port-ktorrent) and of [kget](#port-kget)'s
torrent plugin.

## Flags

- `-D USE_CRYPTO_BACKEND=OpenSSL` — `Auto` falls back to libgcrypt when OpenSSL is missing.
- `-D WITH_XFS=OFF` — Otherwise the build changes with the XFS headers that happen to be installed.

## Notes

configure's checks for `fopen64` and the other 64-bit calls fail on musl. That is expected: large
files work without them.
