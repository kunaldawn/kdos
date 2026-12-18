## About

musl is KDOS's C library: the library that gives every program the standard C functions and its
way of asking the kernel for things. It is also the dynamic linker, the program that loads the
shared libraries a program needs when it starts. Both are one file. `/usr/lib/libc.so` is the
library, and `/lib/ld-musl-x86_64.so.1` is a link to it. That second name is the interpreter that
every dynamically linked program on the system names.

Why KDOS is built on musl rather than glibc, and what that costs, is in
[musl as the host C library](../../../../docs/kdos/01-philosophy/decisions.md#musl-as-the-host-c-library)
and [How KDOS differs](../../../../docs/kdos/01-philosophy/how-kdos-differs.md#the-c-library).

[Part III](../../../../docs/kfs/03-bootstrap/020-musl-libc.md) cross-compiled a first musl. This
port rebuilds it inside the chroot, with the bootstrap's native compiler, and kpkg adopts the
files that step installed. Every package of every later phase is linked against this build.

musl's `configure` is a short script of its own, not an autoconf one. It reads `CC` and `CFLAGS`
from the environment and takes its options in its own form.

## Flags

- `--enable-optimize` — compiles the sources directly under `src/internal`, `src/malloc` and
  `src/string` at `-O3`, a higher optimisation level than the tree's. The makefile appends `-O3`
  to those files' `CFLAGS`, after the exported `-O2`. The switch's default is `auto`, under which
  configure does this only when `CFLAGS` names no optimisation level. The chroot's `CFLAGS`
  carries `-O2`, so with the default the whole library would be built at `-O2`. The patterns are
  `<dir>/*.c` and reach no subdirectory, so the allocator musl builds, under
  `src/malloc/mallocng`, stays at `-O2`. The switch also adds musl's own tuning flags to every
  file (`-fno-align-jumps`, `-fno-align-functions`, `-fno-tree-ch` and the rest), which the
  default leaves out whenever `CFLAGS` names a level.

## Patches

`tz-reload.patch` makes `tzset()` follow a replaced zone file. `tzset()` is the C function that
loads the time zone, and a zone file holds one zone's rules. musl keys its loaded zone by the `TZ`
string alone, and that string is the same before and after a zone change: `/etc/localtime` when
`TZ` is unset, `:/etc/localtime` under the profile [kdos-settingsd](#port-kdos-settingsd) writes.

Without the patch no running program ever re-reads the link, even when it calls `tzset()` itself.
The panel clock and every other program started before the change keep the old zone until they
restart.

With the patch, a `tzset()` whose zone came from a path (`TZ` unset, `:/path`, an absolute or
`./` path) stats that path, following the link. It reloads the zone when the device, inode, size
or modification time differs from the file loaded. A zone name or a POSIX rule is never re-read.

`localtime_r`, `mktime` and `strftime` take no stat and keep the cached zone until something
calls `tzset()`. Qt calls it before every local-time conversion, so Qt and KDE programs follow
within one conversion. A C program that never calls it keeps its zone as before. This is glibc's
rule for `tzset()`.

A zone re-read under an unchanged `TZ` leaves the previous zone file mapped. One mapping is kept
per zone change, for the life of the program. The reason is that other code still points into the
old file. `tm_zone` in every `struct tm` already filled points into that file's abbreviations, as
`tzname[]` does for a zone file with no POSIX footer. Other threads read both without musl's lock;
Qt reads `tm_zone` after releasing its own. Unmapping the file would turn the next such read into
a fault.

Only a change of the `TZ` string itself unmaps the old file, as upstream musl does. A `struct tm`
filled under the old zone afterwards gives `""` from `strftime`'s `%Z`, which checks `tm_zone`
against the zone now loaded. The patch is to be offered upstream on the musl mailing list.

The cross musl of [Part III](../../../../docs/kfs/03-bootstrap/020-musl-libc.md) is built without
the patch: this port replaces it before any shipped program is linked.

## Notes

`build.sh` installs an `ldconfig` into `/usr/sbin` from the port directory. On a glibc system
`ldconfig` rebuilds the loader's cache of libraries. Here it is a script that does nothing and
exits 0. musl's loader keeps no cache: it reads its search path from `/etc/ld-musl-x86_64.path` on
every program start (see
[Other machine files](../../../../docs/kdos/06-reference/configuration.md#other-machine-files)),
so there is nothing to rebuild. The script answers the makefiles and install scripts that run
`ldconfig` after installing a library, whatever arguments they pass.

The loader's path is written into every dynamically linked program as its interpreter, so it can
never move. `/lib` is a link to `/usr/lib` on KDOS, which is why the package records the loader
under `./lib/` and the file lands in `/usr/lib`.

The tree links with `-z pack-relative-relocs`. That option writes relative relocations, the
entries the loader uses to adjust addresses when it loads a file, in a compact form called
`DT_RELR`. musl loads that form from release 1.2.4 on (see
[The release flags](../../../../docs/kdos/05-developer/writing-ports.md#the-release-flags)).
A binary from this tree does not run under an older C library.
