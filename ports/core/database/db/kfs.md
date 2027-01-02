## About

Berkeley DB is an embedded key-value database library. [iproute2](#port-iproute2),
[perl-db-file](#port-perl-db-file) and [xastir](#port-xastir) use it.

## Flags

- `-fpermissive` — configure's tests use implicit declarations; one that fails to compile reads as a missing feature.
- `--enable-compat185` — the old `dbopen()` interface and `<db_185.h>`.
- `--enable-cxx` — the C++ library, `libdb_cxx`.

## Patches

- `atomic.patch` — renames the internal `__atomic_compare_exchange()`, which collides with GCC's built-in of that name.

## Notes

- Stay on 5.3, as `series` says. Later releases are under the AGPL, which would reach every program
  that links `libdb`.
- Repology lists CVE-2017-3604 to CVE-2017-3617, CVE-2019-2708 and CVE-2020-2981 against 5.3.28.
  Oracle fixed them in 6.x and 18.x only and published no detail, so there is no patch to take.
- `build.sh` names three install targets, because `make install` would add the whole HTML manual.
