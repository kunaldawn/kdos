## About

usql is one command-line SQL client for many databases, with `psql`'s backslash commands. You name a
connection as a URL, such as `pg://` or `sq:file.db`.

## Flags

- `CGO_ENABLED=1` — the SQLite and DuckDB drivers bind C libraries.
- `-tags "no_base postgres sqlite3 libsqlite3 mysql csvq duckdb duckdb_use_lib"` — the drivers, in place of upstream's base set.

## Notes

`libsqlite3` and `duckdb_use_lib` make the drivers link the [sqlite](#port-sqlite) and
[duckdb](#port-duckdb) ports. Without them usql carries an SQLite of its own and DuckDB's prebuilt
archives.
