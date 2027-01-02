## About
The database that tells a desktop what kind a file is, and `update-mime-database`, which compiles it. GLib, Qt and
the file managers read the result.

## Flags
- `-D update-mimedb=false` — Keep it off: `kpkg` rebuilds the caches after an install; see
  [Shared indexes](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes).
- `-D build-spec=false` — The specification needs xmlto and is never installed.
