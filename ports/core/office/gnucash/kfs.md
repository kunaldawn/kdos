## About
[GnuCash]{.idx} is a double-entry accounting program for personal and small-business books. It keeps
a book as an XML file.

## Flags
- `CFLAGS="$CFLAGS -Wno-error"` — GnuCash adds `-Werror` to every build, and a newer compiler's warning would stop it.
- `-D WITH_SQL=OFF` — Books in SQLite, MySQL or PostgreSQL need libdbi, which is not a port.
- `-D COMPILE_GSCHEMAS=OFF` — kpkg builds the settings cache, which all packages share, after the install.

## Patches
- `install-rpath.patch` — Keeps only `/usr/lib/gnucash`, where its modules are, in the programs' run path. The package lint reports the `/usr/lib` beside it.

## Notes
`gtest` is in `depends` because configure stops without it, even with no tests built.

Online prices do not work: they need the Perl modules Finance::Quote and JSON::Parse, which are not
ports.
