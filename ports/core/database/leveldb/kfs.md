## About

LevelDB is Google's embedded key-value store: keys kept sorted in a directory of files, with
snapshots, iterators and atomic write batches. In KDOS it is the store [librime](#port-librime)
keeps each user's dictionary and its learned phrases in. 1.23 is upstream's last release.

## Flags

- `-D BUILD_SHARED_LIBS=ON` — `libleveldb.so`; upstream's default is a static archive.
- `-D LEVELDB_BUILD_TESTS=OFF` — the release tarball's `third_party/googletest` is an empty
  submodule directory, so the tests cannot build.
- `-D LEVELDB_BUILD_BENCHMARKS=OFF` — the same, for `third_party/benchmark`.
- `-D LEVELDB_INSTALL=ON` — installs the headers, the library and its CMake package.
- `-D HAVE_SNAPPY=ON` — names Snappy block compression instead of letting
  `check_library_exists` decide from whatever the chroot holds; [snappy](#port-snappy) is in
  `depends`, and the `readelf` line after the install stops the build when the library does not
  link it.
- `-D HAVE_CRC32C=OFF` — no hardware CRC32C library, which is not a port; LevelDB uses its own.
- `-D HAVE_TCMALLOC=OFF` — no tcmalloc, which is not a port; LevelDB uses the C library's
  allocator.

## Notes

LevelDB builds with `-fno-rtti`, so a program that derives a class from one of its types fails
to link for want of its typeinfo. librime only calls it, so the default stands.
