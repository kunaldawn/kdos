## About

[GnuCash]{.idx} is an accounting program for personal and small-business books. It uses
double-entry bookkeeping, in which every transaction is recorded in at least two accounts, with
amounts that must balance. It keeps accounts, transactions, scheduled entries, invoices, customers
and vendors, and it produces reports.

GnuCash is built from several parts. Its engine is a C and C++ library with Scheme
([guile](#port-guile)) on top. The interface is GTK 3. The reports are HTML pages drawn by
[webkitgtk](#port-webkitgtk) through its 4.1 API. In KDOS a book, GnuCash's name for one
set of accounts, is kept as an XML file.

## Flags

- `CFLAGS="$CFLAGS -Wno-error"` — with the same for `CXXFLAGS`. Stops compiler warnings from
  counting as errors. GnuCash's `CMakeLists.txt` puts `-Werror` in front of the compiler flags on
  every Unix build, so a warning that a newer compiler adds stops the build. `-Wno-error` comes
  later on the command line and wins.
- `-D WITH_GNUCASH=ON`, `-D BUILD_SHARED_LIBS=ON` — Build the whole program, not only the engine
  library, with shared libraries. Both are upstream's settings, written out.
- `-D WITH_SQL=OFF` — Build no SQLite, MySQL or PostgreSQL backends for the book. They go through
  libdbi, which is not a port, so books are XML files.
- `-D WITH_AQBANKING=OFF` — Build without AqBanking, which provides online banking (HBCI/FinTS)
  and several file import formats. AqBanking and its Gwenhywfar library are not ports.
- `-D WITH_OFX=ON` — Import OFX bank statements through [libofx](#port-libofx). QIF and CSV import
  are built in regardless.
- `-D WITH_PYTHON=OFF` — Build no Python bindings and no Python plugin. This is upstream's default.
- `-D DISABLE_NLS=ON` — Build no translations. The packager removes every non-English catalogue in
  any case (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so the switch only saves build time.
- `-D COMPILE_GSCHEMAS=OFF` — Do not run `glib-compile-schemas` at install time. That tool builds
  the GSettings schema cache, one file compiled from the settings descriptions (schemas) that
  programs install. The cache is shared by every package, and kpkg rebuilds it after an install as
  one of its
  [shared indexes](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes).

## Patches

- `install-rpath.patch` — drops `${CMAKE_INSTALL_FULL_LIBDIR}` from the run path GnuCash gives its installed programs and libraries, keeping only `/usr/lib/gnucash`, where its own modules are. A run path is a list of directories, stored in a program, where the loader looks for its libraries. The loader searches `/usr/lib` anyway, and the [package lint](../../../../docs/kdos/03-architecture/packaging.md#the-package-lint) reports a plain `/usr/lib` run-path entry.

## Notes

GoogleTest ([gtest](#port-gtest)) is a dependency because the CMake configuration stops with
`GTEST not found` unless it is installed, whether or not the tests are run.

`gnucash-valgrind` is a script that starts GnuCash under Valgrind. An `install(FILES ...)` rule
installs it, which gives it mode 644, so it cannot be run as a program. `build.sh` makes it
executable.

Online price quotes do not work. The Price Database's *Get Quotes* button and
`gnucash-cli --quotes` run `finance-quote-wrapper`, a Perl script that needs the Finance::Quote
and JSON::Parse modules, neither of which is a port. GnuCash itself starts; a quote fetch reports
that Perl is missing those modules and fetches nothing.
