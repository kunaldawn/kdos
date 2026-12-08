## About
[minizip]{.idx} is a small library that reads and writes ZIP archives. It lives in zlib's
`contrib/minizip`. The port installs `libminizip`, with the `<minizip/zip.h>`,
`<minizip/unzip.h>` and `<minizip/ioapi.h>` headers. [chromium](#port-chromium),
[qt6-qtwebengine](#port-qt6-qtwebengine), [keepassxc](#port-keepassxc),
[wireshark](#port-wireshark), [vlc](#port-vlc) and the other ports that name it in `depends`, the
recipe's list of packages a port needs, include those headers.

It is built from the zlib release archive itself. That is why the recipe's `source` saves zlib's
tarball under the port's own name. The version is the zlib release it comes from.

The zlib-ng fork of the library is the separate [minizip-ng](#port-minizip-ng) port, which
installs under its own names, so the two can be installed together.

## Notes
`build.sh` works in `contrib/minizip` alone. The rest of the zlib tree is not built, and the
library links the [zlib](#port-zlib) port. That directory carries a `configure.ac` and a
`Makefile.am` but no generated `configure`, so `autoreconf -fi` makes one.

`zlib-1.2.8-minizip-include.patch` carries its own description: it makes `crypt.h` include
`zconf.h` for the `z_crc_t` type it uses.
