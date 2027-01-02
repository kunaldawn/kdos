## About

GDBM is GNU's small key-value database library. Perl, python3 and avahi use it.

## Flags

- `--enable-libgdbm-compat` — builds the `dbm` and `ndbm` interfaces, which musl lacks and the modules of perl and python3 need.
- `--disable-nls` — with it on, gdbm would link [libintl](#port-libintl) or not, depending on the build order.
