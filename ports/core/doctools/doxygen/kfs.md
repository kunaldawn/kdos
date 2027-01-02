## About
Doxygen makes reference documentation from comments in source code. It is in `30_foundation` because
[libxml2](#port-libxml2) needs it: its Python bindings are made from doxygen's XML, and configure stops
with "cannot find doxygen" otherwise.

## Flags
- `-Duse_sys_sqlite3=ON` — uses the [sqlite](#port-sqlite) port, not the bundled copy.
