## About

hfsprogs is `mkfs.hfsplus` and `fsck.hfsplus` for Apple's HFS+, from Fedora's port of Apple's tools.
[gparted](#port-gparted) runs them.

## Flags

- `-fblocks` — Apple's code uses C blocks, which only [clang](#port-clang) compiles.
- `-DLINUX=1`, `-DBSD=1` — Choose the Linux code over the Darwin and classic Mac OS code.
- `'-D__P(x)=x'` — Defines a glibc macro the sources use; the quotes protect the parentheses from
  make's shell.

## Patches

- `fix-stdarg.patch` — Splits `print_to_mem()`, so that no `NULL` is passed as a `va_list`.
- `musl-compat.patch` — Drops `<sys/sysctl.h>`, adds missing includes and uses the standard `va_copy`.

## Notes

- The `make` line replaces upstream's `CFLAGS` and `LDFLAGS` whole. At a bump, compare them with the
  makefile: a flag left out is missing everywhere.
- **The source's URL contains its MD5**, in the recipe's `_md5`. A bump changes both that and
  `sha256`.
- `<sys/cdefs.h>` comes from [libbsd](#port-libbsd), not musl, and `depends` does not name it.
