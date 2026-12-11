## About

libewf reads and writes the Expert Witness Compression Format. These are the `.E01` and `.Ex01`
(and SMART `.s01`) evidence files that forensic acquisition tools produce: a disk image split into
segments, compressed, and carrying hashes of the acquired data. It reads the logical evidence
files, `.L01` and `.Lx01`, as well.

The package holds the library and the `ewf` tools:

- `ewfacquire` and `ewfacquirestream`, to make an image;
- `ewfinfo`, `ewfverify`, `ewfexport`, `ewfrecover` and `ewfdebug`;
- `ewfmount`, which presents an image as a raw file through FUSE. FUSE is the Linux interface
  that lets an ordinary program provide a file system.

[sleuthkit](#port-sleuthkit) and [testdisk](#port-testdisk) open evidence files through it. It is
one of the libyal libraries, as are [libbfio](#port-libbfio), [libvhdi](#port-libvhdi),
[libvmdk](#port-libvmdk) and [libvslvm](#port-libvslvm).

## Flags

- `--with-libcerror=no`, `--with-libcthreads=no`, `--with-libcdata=no`, `--with-libcdatetime=no`,
  `--with-libclocale=no`, `--with-libcnotify=no`, `--with-libcsplit=no`, `--with-libuna=no`,
  `--with-libcfile=no`, `--with-libcpath=no`, `--with-libbfio=no`, `--with-libfcache=no`,
  `--with-libfdata=no`, `--with-libfdatetime=no`, `--with-libfguid=no`, `--with-libfvalue=no`,
  `--with-libhmac=no`, `--with-libcaes=no`, `--with-libodraw=no`, `--with-libsmdev=no`,
  `--with-libsmraw=no` — for each of these libyal support libraries, "no" means "use the local
  version": the copy in the release tarball is compiled into `libewf` and the tools. None of them
  but libbfio is a port, and without the switch configure would link any copy it found installed
  instead. libbfio has a port, but libewf keeps its own copy: its consumers open an image
  by file name (`libewf_handle_open()` in sleuthkit), so no libbfio object crosses into libewf
  from outside.
- `--enable-multi-threading-support`, `--with-pthread` — build the thread-safe library on POSIX
  threads, so that a program can call it from several threads at once. Both are upstream's
  defaults when pthreads is found.
- `--enable-openssl-evp-md`, `--with-openssl` — compute the MD5, SHA-1 and SHA-256 hashes of the
  image data with OpenSSL's EVP digests instead of the bundled libhmac's own code. EVP is
  OpenSSL's general interface to its hash and cipher functions.
- `--enable-openssl-evp-cipher` — do AES with OpenSSL's EVP ciphers in the bundled libcaes.
- `--with-zlib`, `--with-adler32=zlib` — compress and decompress with [zlib](#port-zlib), and take
  the Adler-32 checksums from zlib rather than from libewf's own implementation.
- `--with-bzip2` — build libewf's bzip2 chunk compression on [bzip2](#port-bzip2), for `Ex01`
  images whose chunks are bzip2-compressed. Upstream's README lists bzip2 compression of `Ex01` as
  not supported, a work in progress.
- `--with-libuuid` — generate image GUIDs with util-linux's `libuuid`, found through its
  pkg-config file. `ewfacquire` writes one into each image it makes. The switch names no
  directory on purpose. Given one, this release's `libuuid.m4` finds the library and then fails
  configure, because it tests that result for a `yes` that it never sets.
- `--with-libfuse` — build `ewfmount` on libfuse. The tree's [fuse](#port-fuse) is libfuse 3,
  which configure finds and `ewfmount` uses through its `HAVE_LIBFUSE3` code.
- `--disable-rpath` — link the tools without an `RPATH` to `/usr/lib`. An `RPATH` is a library
  search directory recorded inside a program.
- `--disable-python` — build no `pyewf` module. This is upstream's default.

## Notes

The loop after `configure` reads `common/config.h`, the file where configure records what it
found. The loop stops the build unless multi-threading on POSIX threads, zlib, bzip2, libcrypto,
`uuid_generate_random` and libfuse 3 were all found. configure treats every one of them as
optional, and would otherwise build a smaller libewf without saying so.

Threading is read from `HAVE_MULTI_THREAD_SUPPORT` and `HAVE_PTHREAD_H`, the two defines the
bundled libcthreads is compiled by. `HAVE_PTHREAD` cannot be the test: this release's `pthread.m4`
defines it only for a result of `pthread`, and the result it sets is `yes` or `no`.

`rm -f $PKG/usr/lib/*.la` removes the libtool archive the install leaves behind.
