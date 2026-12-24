## About

libbsd provides functions and headers that are found on the BSD operating systems and missing
from the Linux C libraries, so that software written for the BSDs builds unchanged. Examples are
`strlcpy()`, `reallocarray()`, `arc4random()`, `setproctitle()`, `<sys/queue.h>` and
`<sys/tree.h>`.

In KDOS, `samba` and its `talloc`, `tdb` and `tevent`, `xwayland`, `libICE`, `libXdmcp`,
`libtirpc`, `netcat`, `zeromq` and others link it. Its hash functions come from `libmd`.

## Flags

- `CFLAGS="$CFLAGS -Doff64_t=off_t"` — Defines `off64_t` as `off_t` for the whole build. Both are
  C types for a position in a file. musl, the C library, defines no `off64_t`, and its `off_t` is
  64 bits, so the two name the same type. No source file in this release names `off64_t`
  (`funopen.c` uses `off_t`), so the definition changes nothing in what is compiled.

## Patches

- `sys-cdefs-no-self-include.patch` — Applied to the installed copy at `$PKG/usr/include/sys/cdefs.h` and not to the source (see the note below). It comments out that file's own `#include <sys/cdefs.h>`. In that place the file is itself `<sys/cdefs.h>`, and the include comes before the file's include guard, the check that stops a header being read twice, so the file would include itself without end.

## Notes

- **Three headers are copied into `/usr/include/sys`.** musl has no `<sys/cdefs.h>`,
  `<sys/queue.h>` or `<sys/tree.h>`, and a good deal of BSD-derived code includes them by those
  names. After the install, `build.sh` copies libbsd's versions of the three from
  `/usr/include/bsd/sys` to `/usr/include/sys`, so that they resolve as system headers. The patch
  then makes the copied `cdefs.h` safe in that place.
