## About
usql is a universal command-line SQL client: one program that talks to many kinds of database. It
is modelled on PostgreSQL's `psql`, with the same backslash commands, variables and completion.
It reaches each kind of database through Go's `database/sql` drivers, and you name a connection
as a URL (`pg://`, `sq:file.db`, `my://`, `dk:file.duckdb`). It can copy query results between
databases with `\copy`.

## Flags
- `CGO_ENABLED=1` — Build with cgo, the part of Go that lets Go code call C code. The SQLite and
  DuckDB drivers need it, because both bind a C library.
- `-tags "no_base postgres sqlite3 libsqlite3 mysql csvq duckdb duckdb_use_lib"` — Choose the
  drivers. `no_base` drops upstream's base set (PostgreSQL, MySQL, SQLite, Microsoft SQL Server,
  Oracle, ClickHouse and CSVQ). The tags after it add back PostgreSQL, SQLite, MySQL and CSVQ (CSV,
  TSV and JSON files queried as tables), and add DuckDB, which is not in the base set.
  `libsqlite3` makes `go-sqlite3` link the system [sqlite](#port-sqlite) instead of compiling the
  SQLite amalgamation it carries. `duckdb_use_lib` makes DuckDB's Go bindings link the system
  `libduckdb` from [duckdb](#port-duckdb) instead of the prebuilt static archives the bindings
  carry in `lib/linux-amd64`.

## Notes
usql is built from a vendor bundle, `usql-vendor-<version>.tar.xz`: an archive that holds the Go
modules the program depends on, so the build needs no network. `ports/fetch` makes it with
`go mod vendor`; see [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

The installed binary NEEDs `libsqlite3.so.0` and `libduckdb.so`: it records both shared libraries
as ones the loader must find when the program starts.
