## About
libbsd gives Linux the functions and headers that BSD software expects, such as `setproctitle()` and
`<sys/queue.h>`. samba, xwayland, libtirpc and zeromq link it.

## Flags
- `CFLAGS="$CFLAGS -Doff64_t=off_t"` — musl has no `off64_t`; its `off_t` is 64 bits.

## Patches
- `sys-cdefs-no-self-include.patch` — Removes `#include <sys/cdefs.h>` from the copy installed as
  `/usr/include/sys/cdefs.h`, which would include itself without end.

## Notes
musl has no `<sys/cdefs.h>`, `<sys/queue.h>` or `<sys/tree.h>`. `build.sh` copies libbsd's into
`/usr/include/sys`, where BSD-derived code looks for them. The patch goes onto the copy in `$PKG`, after
the install, and not onto the source.
