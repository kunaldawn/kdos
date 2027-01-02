## About
`ls`, `cp`, `sort`, `date` and the rest, rebuilt after the bootstrap with more libraries.

## Flags
- `FORCE_UNSAFE_CONFIGURE=1` — Let configure run as root.
- `fu_cv_sys_stat_statvfs=n` — Use `statfs`: musl's `statvfs` cuts file system ids to 32 bits.
- `--without-openssl` — Use the built-in digest code.
- `--with-libgmp` — Stop if [gmp](#port-gmp) is missing.
- `--enable-acl`, `--enable-xattr`, `--enable-libcap` — Keep ACLs and attributes in copies, and
  colour files with capabilities.
- `--enable-install-program=arch,hostname` — Not `kill` or `uptime`: [util-linux](#port-util-linux)
  and [procps-ng](#port-procps-ng) own them.
- `LIBS="-lutmps -lskarnet"` — Read login records through [utmps](#port-utmps); musl's functions are
  stubs.
