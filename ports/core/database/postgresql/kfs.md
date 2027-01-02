## About

PostgreSQL is the relational database server, with `psql`, the contrib modules and `libpq`, through
which gdal, qgis, LibreOffice and Qt connect. The `76_postgresql` service runs it once you have made
a cluster; see [Services](../../../../docs/kdos/02-user-guide/administration.md#services).

## Flags

- `--with-icu` — needed to sort text by language: musl's `strcoll()` compares bytes.
- `--with-uuid=e2fs` — builds `uuid-ossp` on util-linux's `libuuid`.
- `--with-system-tzdata=/usr/share/zoneinfo` — uses [tzdata](#port-tzdata), so one update of the zones reaches the database.
- `--without-llvm` — no JIT for queries. Before you turn it on, check that this release knows the [llvm](#port-llvm) port's major version.

## Notes

- A new major version refuses the old one's cluster. Dump first, with
  `sudo -u postgres pg_dumpall > ~/postgres.sql`. After the update move `/var/lib/postgres/data`
  aside, run `sudo -u postgres initdb -D /var/lib/postgres/data`, start the service and load the dump
  with `sudo -u postgres psql -d postgres -f - < ~/postgres.sql`. `pg_upgrade` needs both versions
  installed, and the port has one.
- `world-bin` builds no manual pages; `build.sh` makes them from `doc/src/sgml`.
- The service needs `--stop-grace 30`. The default five seconds can kill the server in its last
  checkpoint, and the next start is a crash recovery.
- `kpkgadd` creates directories with mode `0755`, so `postinstall.sh` sets `/var/lib/postgres` back to
  `0700`.
