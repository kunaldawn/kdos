## About
[Node.js]{.idx} runs JavaScript outside a browser. [chromium](#port-chromium), [firefox-esr](#port-firefox-esr) and
[qt6-qtwebengine](#port-qt6-qtwebengine) need it to build.

## Flags
- `--shared-cares` — This and the other `--shared` switches link the ports, not the copies in the source.
- `--openssl-use-def-ca-store` — Trusts the system's certificates.
- `--v8-enable-temporal-support` — Otherwise configure drops `Temporal` with a warning.

## Notes
- **[sqlite](#port-sqlite) must keep two options**, `--session` and `SQLITE_ENABLE_COLUMN_METADATA`, or the
  link fails here.
- **`CFLAGS` must say `-O3`.** The exported flags come after Node's own.
