## About

libnghttp2 implements HTTP/2. [curl](#port-curl), [cmake](#port-cmake), [nodejs](#port-nodejs),
[libsoup3](#port-libsoup3) and [wireshark](#port-wireshark) link it.

## Flags

- `--enable-lib-only` — build the library and none of the programs; otherwise each one depends on
  what is installed.

## Notes

`make install` installs the manual pages of the programs even so, and `build.sh` deletes them.
