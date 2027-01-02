## About

libgit2 is Git as a C library. cargo and many Rust programs link it in place of a bundled copy, and
so do KiCad, Horizon EDA and [kup](#port-kup).

## Flags

- `-DREGEX_BACKEND=pcre2` — Left unset, the build takes a bundled PCRE2, because musl has no
  `regcomp_l`.
- `-DUSE_BUNDLED_ZLIB=OFF` — Links the port.
- `-DUSE_SSH=libssh2` — SSH remotes, off by default.
- `-DUSE_HTTPS=OpenSSL` — Names the library; the default picks one.
- `-DUSE_SHA1=CollisionDetection` — Refuses objects made with the known SHA-1 collision attack;
  OpenSSL's plain SHA-1 does not.
- `-DUSE_GSSAPI=OFF` — krb5 is built in a later phase.
- `-DBUILD_CLI=OFF` — No `git2` program.
