## About
GNU tar. kpkg unpacks every source and package with it, so it is the second port of `20_selfhost`.

## Flags
- `FORCE_UNSAFE_CONFIGURE=1` — Let configure run as root.
- `--disable-acl`, `--without-posix-acls` — Need both, so that tar is the same whether or not
  [acl](#port-acl) is installed.
- `--with-xattrs` — Name `--xattrs` support, which musl's own functions provide.

## Notes
CVE-2026-18477 (`--listed-incremental`) and CVE-2026-18508 (`--one-top-level`) are open in 1.35. No
KDOS tool passes either option. A release after 1.35 has the fixes.
