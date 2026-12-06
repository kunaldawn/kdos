## About

libewf reads and writes the Expert Witness Compression Format, the `.E01` and `.Ex01` (and SMART
`.s01`) evidence files that forensic acquisition tools produce: a disk image split into segments,
compressed, and carrying hashes of the acquired data. It reads the logical evidence files, `.L01`
and `.Lx01`, as well. The package holds the library and the `ewf`
tools: `ewfacquire` and `ewfacquirestream` to make an image, `ewfinfo`, `ewfverify`, `ewfexport`,
`ewfrecover` and `ewfdebug`, and `ewfmount`, which presents an image as a raw file through FUSE.
[sleuthkit](#port-sleuthkit) and [testdisk](#port-testdisk) open evidence files through it. It is
one of the libyal libraries, as are [libbfio](#port-libbfio), [libvhdi](#port-libvhdi),
[libvmdk](#port-libvmdk) and [libvslvm](#port-libvslvm).

## Flags

- `--with-libcerror=no`, `--with-libcthreads=no`, `--with-libcdata=no`, `--with-libcdatetime=no`,
  `--with-libclocale=no`, `--with-libcnotify=no`, `--with-libcsplit=no`, `--with-libuna=no`,
  `--with-libcfile=no`, `--with-libcpath=no`, `--with-libbfio=no`, `--with-libfcache=no`,
  `--with-libfdata=no`, `--with-libfdatetime=no`, `--with-libfguid=no`, `--with-libfvalue=no`,
  `--with-libhmac=no`, `--with-libcaes=no`, `--with-libodraw=no`, `--with-libsmdev=no`,
  `--with-libsmraw=no` — For each of these libyal support libraries, "no" means "use the local
  version": the copy in the release tarball is compiled into `libewf` and the tools. None of them
  but libbfio is a port, and without the switch configure would link any copy it found installed
  instead. libbfio has a port, but libewf keeps its own: its consumers open an image by file name
  (`libewf_handle_open()` in sleuthkit), so no libbfio object crosses into libewf from outside.
- `--enable-multi-threading-support`, `--with-pthread` — Build the thread-safe library on POSIX
  threads. Both are upstream's defaults when pthreads is found.
- `--enable-openssl-evp-md`, `--with-openssl` — Compute the MD5, SHA-1 and SHA-256 hashes of the
  image data with OpenSSL's EVP digests instead of the bundled libhmac's own code.
- `--enable-openssl-evp-cipher` — Do AES with OpenSSL's EVP ciphers in the bundled libcaes.
- `--with-zlib`, `--with-adler32=zlib` — Compress and decompress with [zlib](#port-zlib), and take
  the Adler-32 checksums from zlib rather than from libewf's own implementation.
- `--with-bzip2` — Build libewf's bzip2 chunk compression on [bzip2](#port-bzip2), for `Ex01` images
  whose chunks are bzip2-compressed. Upstream's README lists bzip2 compression of `Ex01` as not supported, a work in progress.
- `--with-libuuid` — Generate image GUIDs with util-linux's `libuuid`, found through its
  pkg-config file; `ewfacquire` writes one into each image it makes. The switch names no
  directory: given one, this release's `libuuid.m4` finds the library and then fails configure,
  because it tests that result for a `yes` that it never sets.
- `--with-libfuse` — Build `ewfmount` on libfuse. The tree's [fuse](#port-fuse) is libfuse 3, which
  configure finds and `ewfmount` uses through its `HAVE_LIBFUSE3` code.
- `--disable-rpath` — Link the tools without an `RPATH` to `/usr/lib`.
- `--disable-python` — Build no `pyewf` module; upstream's default.

## Notes

The loop after `configure` reads `common/config.h` and stops the build unless pthreads, zlib,
bzip2, libcrypto, `uuid_generate_random` and libfuse 3 were all found. configure treats every one
of them as optional and would otherwise build a smaller libewf without saying so.

`rm -f $PKG/usr/lib/*.la` removes the libtool archive the install leaves behind.
