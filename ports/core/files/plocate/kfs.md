## About
plocate finds files by name. It does not walk the disk each time you search. It looks the name up
in an index built ahead of time, so there are two commands: `updatedb` builds the index, and
`locate` (a link to `plocate`) searches it.

Upstream's design is a setgid program reading one shared index of the whole machine. A setgid
program runs with the group its file belongs to, whoever starts it. KDOS keeps an index per user
instead. Each index is built from that user's home directory into their own cache, and the binary
ships without a setgid bit.

The pieces that make this work are `kdos-updatedb`, the nightly timer and the `LOCATE_PATH` that
`/etc/profile.d/40-plocate.sh` exports. They are described in
[No setgid binaries, and a per-user locate index](../../../../docs/kdos/03-architecture/security-model.md#no-setgid-binaries-and-a-per-user-locate-index).

## Flags
- `-Dinstall_systemd=false` — Install no systemd service and timer for `updatedb`. Upstream's
  default is on, and installs them when it finds systemd. KDOS has no systemd, and a session timer
  rebuilds the per-user index.
- `-Dinstall_cron=false` — Install no `/etc/cron.daily/plocate` script (it converts an mlocate
  database). Off is also upstream's default.

## Patches
- `musl-statx.patch` — Removes `#include <linux/stat.h>` from `io_uring_engine.h`. musl is the C library of the KDOS host. Its `<sys/stat.h>`, which `liburing.h` includes, already declares `struct statx` and the `STATX_*` masks. The kernel header adds a second definition, and every file that includes `io_uring_engine.h` then fails to compile.
- `locate-path-replaces-default.patch` — Makes a set, non-empty `LOCATE_PATH` replace the compiled-in database, `/var/lib/plocate/plocate.db`, instead of being searched after it. plocate exits on the first database it cannot open, so with the default kept in front every search would fail before the user's own index is read. A database given with `-d` still takes the default's place, and `LOCATE_PATH` is searched after it.

## Notes
The release tarball is flat: its files are not wrapped in a directory. kpkg strips the top level
from a first source, and here that would leave no `meson.build`, the file the Meson build tool
reads first. `build.sh` therefore unpacks the tarball again into `$SRC` itself (see
[Sources, and what each one becomes](../../../../docs/kdos/05-developer/writing-ports.md#sources-and-what-each-one-becomes)).

`meson install` installs `plocate` mode `rwxr-sr-x`, group `plocate`. An install script also
creates `/var/lib/plocate` with a `CACHEDIR.TAG` in it. `build.sh` resets the binary to 0755 and
deletes the directory afterwards. The image carries no setgid file and no `plocate` group, and a
shared database directory would hold nothing.

Because there is no `plocate` group, `kdos-updatedb` has to pass `--require-visibility no`. With
the visibility check on, `updatedb` looks the group up, prints `Unknown group plocate` and exits
without writing an index.

`plocate` uses io_uring, a Linux kernel interface for asynchronous input and output, through
[liburing](#port-liburing) when meson finds it. When meson does not find it, `plocate` is built
without io_uring and no error is reported. The `depends` line in `kpkgbuild`, which names
`liburing`, is what guarantees it is there.
