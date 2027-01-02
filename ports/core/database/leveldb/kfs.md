## About

LevelDB is Google's embedded key-value store. [librime](#port-librime) keeps each user's dictionary
in it.

## Flags

- `-D LEVELDB_BUILD_TESTS=OFF`, `-D LEVELDB_BUILD_BENCHMARKS=OFF` — the release archive has neither googletest nor benchmark.
- `-D HAVE_SNAPPY=ON` — asks for compression by name; `build.sh` stops if the library does not link snappy.
- `-D HAVE_CRC32C=OFF`, `-D HAVE_TCMALLOC=OFF` — neither is a port.

## Notes

LevelDB is built with `-fno-rtti`: a program that derives a class from one of its types does not link.
