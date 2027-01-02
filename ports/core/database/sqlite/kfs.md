## About

SQLite is an SQL database engine in a library. A great many ports store their data with it: python3,
both Qt bases, nss, gdal and podman among them.

## Flags

- `-DSQLITE_ENABLE_COLUMN_METADATA=1`, `-DSQLITE_ENABLE_UNLOCK_NOTIFY`, `-DSQLITE_ENABLE_DBSTAT_VTAB=1`, `-DSQLITE_ENABLE_STMTVTAB` — interfaces that some programs call, off by default.
- `-DSQLITE_ENABLE_FTS3_TOKENIZER=1`, `-DSQLITE_ENABLE_FTS3_PARENTHESIS` — a program's own tokenizers, and `AND`, `NOT` and brackets in a full-text query.
- `-DSQLITE_SECURE_DELETE` — overwrites deleted content with zeros.
- `-DSQLITE_MAX_VARIABLE_NUMBER=250000`, `-DSQLITE_MAX_EXPR_DEPTH=10000` — raise upstream's limits on a statement's parameters and depth.
- `-DSQLITE_ENABLE_RTREE=1` — gdal's GeoPackage driver needs it.
- `-DSQLITE_ENABLE_GEOPOLY=1` — polygon functions on top of it.
- `--enable-fts3`, `--enable-fts4`, `--enable-fts5` — full-text search.
- `--session` — records changes to a database as a changeset.
- `--dbpage` — the shell's `.recover` needs it.
- `--soname=legacy` — gives the library the soname `libsqlite3.so.0`.

## Notes

- Without `--soname=legacy` the library has no soname, and every program linked to it asks for the
  bare `libsqlite3.so`.
- The `sqlite3` shell compiles its own copy of `sqlite3.c`, so a switch must reach both; `CPPFLAGS`
  does.
