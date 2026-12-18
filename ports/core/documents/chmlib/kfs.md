## About

CHMLib is a library that reads Microsoft Compiled HTML Help (`.chm`) files, the format of Windows
help and of many ebooks. A `.chm` is one file with many files packed inside it. CHMLib lists
those files and decompresses them.

In KDOS, [calibre](#port-calibre) depends on it. calibre reads CHM books through `pychm`, a
Python binding to this library, and calibre's recipe builds `pychm` into its bundle.

The release tarball is taken from Debian's archive. The port also builds the example programs.
One of them is `extract_chmLib`, which unpacks a `.chm` into a directory.

## Flags

- `--enable-pthread` — Builds the thread-safe library, which guards each open file's state with
  mutexes (locks that let one thread at a time use the state). This is the default; the recipe
  states it.
- `--enable-pread` — Reads with `pread()` instead of an `lseek()` and `read()` pair. `pread()`
  takes the offset to read at as an argument, so it does not move a shared file position. This
  is also the default.
- `--disable-io64` — Builds without the `pread64` and `lseek64` calls of the 64-bit path. That
  path has nothing to link against on musl, the C library KDOS uses. musl's `off_t`, the type
  that holds a file offset, is 64 bits wide, and musl exports no `pread64` or `lseek64` symbol.
  Under `_LARGEFILE64_SOURCE` its headers only define each name as the plain function. Without
  this flag, configure would probe for `lseek64`, fail to link it, and turn the path off with a
  warning.
- `--enable-examples` — Builds and installs the example programs: `extract_chmLib`,
  `enum_chmLib`, `enumdir_chmLib`, `chm_http`, which serves a `.chm` over HTTP to a browser, and
  `test_chmLib`.

## Patches

- `0001-chmlib-implicit-declarations.patch` — Debian's patch, with a DEP-3 `Description:` header rather than a `Subject:`. It adds `#include <unistd.h>` and `#include <arpa/inet.h>` to `src/chm_http.c`, which calls functions from both headers without including them. It also defines `_LARGEFILE64_SOURCE` at the top of `src/chm_lib.c`, so that the 64-bit file functions are declared when that path is built.

## Notes

The path built here passes each read offset to `pread()` cast to `unsigned int`. An
`unsigned int` is 32 bits wide and holds no offset of 4 GiB or more, so the library cannot read
past the first 4 GiB of a file.
