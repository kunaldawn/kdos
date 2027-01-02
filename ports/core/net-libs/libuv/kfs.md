## About

libuv is the event loop under [nodejs](#port-nodejs), [neovim](#port-neovim) and
[cmake](#port-cmake). Because cmake needs it, it is built in `30_foundation`.

## Flags

- `-g0` — `configure.ac` adds `-g`; this cancels it.

## Notes

The release tarball has no `configure`. `autogen.sh` makes it, so autoconf, automake and libtool are
in `depends`.
