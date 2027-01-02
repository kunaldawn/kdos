## About

POCO is a family of C++ libraries for networked programs. [mumble](#port-mumble) uses its XML and
Zip parts.

## Flags

- `-DPOCO_UNBUNDLED=ON` — link the tree's zlib, pcre2, utf8proc and expat, not the copies in the
  source.
- `-DENABLE_FASTLOGGER=OFF` — it compiles a bundled logging library, even unbundled; on by default.
- `-DENABLE_CRYPTO=ON`, `-DENABLE_NETSSL=ON`, `-DENABLE_JWT=ON` — dropped silently without OpenSSL
  unless named.
- `-DENABLE_MONGODB=OFF`, and the other clients, servers and compilers — nothing uses them.

## Notes

- Every database switch must be off by name. Any one left on turns `-DENABLE_DATA=OFF` back on.
- Even unbundled, `libPocoFoundation` compiles two files of its own PCRE2 copy, because
  `libpcre2-8.so` does not export the Unicode tables it reads.
