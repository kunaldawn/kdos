## About

libpsl knows the Public Suffix List, the domains under which anyone may register a name.
[curl](#port-curl), [libsoup3](#port-libsoup3) and [networkmanager](#port-networkmanager) refuse a
cookie for a whole suffix with it.

## Flags

- `--enable-runtime=libidn2` — stop when [libidn2](#port-libidn2) is missing; otherwise configure
  silently takes ICU or nothing.

## Notes

- The built-in list is as old as the release, and no port installs a newer one.
- `make install` skips `libpsl.3` without gtk-doc, so `build.sh` installs the finished page from the
  tarball.
