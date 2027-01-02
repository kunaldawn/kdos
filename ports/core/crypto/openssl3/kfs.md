## About
The OpenSSL 3.5 runtime, beside [openssl](#port-openssl), for Qt 5 and for binaries built elsewhere.
It installs two libraries and no headers, so no port builds against it by accident; see
[A second version beside the first](../../../../docs/kdos/05-developer/writing-ports.md#a-second-version-beside-the-first).

## Flags
- `no-module` — Put the legacy provider inside the library, so it never loads OpenSSL 4's
  `legacy.so`.

## Notes
When `version` changes, change `_openssl` in `qt5-qtbase`, `qca-qt5` and `mumble` too. Their headers
would otherwise describe another release than the library they load. Keep
`series = 3.5`, the long-term line.
