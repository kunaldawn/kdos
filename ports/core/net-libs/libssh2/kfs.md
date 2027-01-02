## About

libssh2 is an SSH client library. [curl](#port-curl) uses it for `scp://` and `sftp://`, and
[libgit2](#port-libgit2) for SSH remotes. [vlc](#port-vlc), [mc](#port-mc), [nmap](#port-nmap),
[aria2](#port-aria2) and [libvirt](#port-libvirt) link it too.

## Flags

- `--with-crypto=openssl` — the default takes the first of five libraries that it finds.
- `--with-libz` — stop when zlib is missing, instead of leaving compression out.
- `--disable-examples-build` — the examples are built by default.

## Notes

- The patches are upstream's security fixes after 1.11.1, and `04` adds a macro that `05` needs.
  Apply them in order. A later release has them all, so a bump deletes the series.
- The `libssh2-sys` crate looks for this library only with `LIBSSH2_SYS_USE_PKG_CONFIG=1`. Otherwise
  it silently compiles its own copy; see
  [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust).
