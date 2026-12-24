## About
Berkeley DB is the embedded key-value database library. Embedded means a program uses it as a
library, with no server to run. Key-value means the program stores each value under a key and
looks it up by that key. Berkeley DB keeps its data in files and offers four ways to organise
them, called access methods: B-tree, hash, queue and record-number. It also provides
transactions, locking and recovery.

The port builds:

- the C library `libdb`;
- the C++ binding `libdb_cxx`;
- the `db_185.h` compatibility interface;
- the `db_*` utilities (`db_dump`, `db_load`, `db_verify`, `db_recover` and the rest).

Among the ports built on it are [iproute2](#port-iproute2), [perl-db-file](#port-perl-db-file)
(Perl's `DB_File` module) and [xastir](#port-xastir).

## Flags
- `-fpermissive` — Added to `CFLAGS`, the options passed to the C compiler, so that configure's
  test programs still compile. Those programs are written with implicit function declarations and
  implicit `int`, and the compiler rejects both by default. A test that fails to compile reads to
  configure as a missing feature.
- `--enable-compat185` — Build the DB 1.85 compatibility interface, `dbopen()` and `<db_185.h>`.
  Programs written to the original BSD `db` API need it.
- `--enable-cxx` — Build the C++ API, `libdb_cxx` and `<db_cxx.h>`.

## Patches
- `atomic.patch` — Renames Berkeley DB's internal `__atomic_compare_exchange()` in `src/dbinc/atomic.h` to `__atomic_compare_exchange_db()`. GCC has a built-in function of that name, and a static inline function that redefines it does not compile.

## Notes
configure is run from `build_unix`, as `../dist/configure`. `build_unix` is the directory that
Berkeley DB's own build instructions use.

`make install` would also run `install_docs`, which copies Berkeley DB's whole HTML documentation
set into the package. `build.sh` names the other three install targets instead:
`install_include`, `install_lib` and `install_utilities`. It then installs the licence by hand,
and checks that `db.h` and `libdb.so` are in the package.

The recipe stays on the 5.3 line with its `series` key. Oracle's later Berkeley DB
releases, 6.x and 18.x, are licensed under the AGPL. A bump past 5.3 is therefore a licence
change for every program that links `libdb`, not a version change.

The advisories that repology matches against 5.3.28 are CVE-2017-3604 to CVE-2017-3617,
CVE-2019-2708 and CVE-2020-2981. They are Oracle Critical Patch Update entries, ranged by the 6.x
and 18.x releases that fixed them. Oracle published no detail of them and no fix for 5.3. Alpine
carries none, and Debian's tracker files them as Oracle's product rather than its `db5.3`.
