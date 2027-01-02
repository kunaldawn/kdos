## About
Reads and writes forensic evidence files (`.E01`, `.Ex01`, `.L01`), with tools that make, verify and
mount them. [sleuthkit](#port-sleuthkit) and [testdisk](#port-testdisk) open images through it.

## Flags
- `--with-libcerror=no` — For this and the other `=no` switches, "no" means the copy in the source.
  Without it, configure links any installed one. [libbfio](#port-libbfio) is a port, but no libbfio
  object passes into libewf, so its own copy is safe.
- `--with-libuuid` — Give it no directory. With one, this release's `libuuid.m4` fails configure after
  it has found the library.
- `--with-adler32=zlib` — Take the checksums from zlib.

## Notes
- configure drops threads, zlib, bzip2, OpenSSL, libuuid and FUSE without an error. The loop after it
  stops the build.
- Test for threads with `HAVE_MULTI_THREAD_SUPPORT`. This release never defines `HAVE_PTHREAD`.
