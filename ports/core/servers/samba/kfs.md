## About
Samba shares folders and printers with Windows and other machines over SMB, and opens what they share.
[gvfs](#port-gvfs), [kodi](#port-kodi) and [vlc](#port-vlc) open `smb://` addresses with its library. This
build cannot join or run a Windows domain.

## Flags
- `XSLTPROC="xsltproc --maxdepth 10000"` — the manual of `smb.conf` nests deeper than the default allows,
  and the build would stop at its very end.
- `--enable-fhs` — Samba refuses `--prefix=/usr` without it.
- `--with-lockdir=/var/lib/samba/lock` — the default is in `/run/lock`, which every user can write. A
  client run first would own `msg.lock` there, and `smbd` then exits at every start.
- `--bundled-libraries='!talloc,!tdb,!tevent,ALL'` — takes these three from their ports and makes a
  missing one an error.
- `--without-ldb-lmdb` — needed with `--without-ad-dc`, or configure asks for lmdb.
- `--without-ldap` — with `--without-ads`, so that the [openldap](#port-openldap) in the build root does
  not turn them on.
- `--without-pam` — accounts are checked against Samba's own list, which `smbpasswd` writes.
- `--with-acl-support` — without it a Windows client cannot change permissions.
- `--with-libunwind` — musl has no `backtrace()`, and configure stops when it finds neither. It comes from
  [libunwind-nongnu](#port-libunwind-nongnu).
- `--with-shared-modules='vfs_io_uring,!vfs_snapper'` — makes a missing [liburing](#port-liburing) an
  error, and drops a module that needs snapper, which is not a port.
- `--disable-spotlight` — needs an Elasticsearch server.

## Patches
- `musl-netlink.patch` — makes two configure tests pass on musl; without it `smbd` misses changes of the machine's addresses.

## Notes
Keep the two `grep` lines after configure. Samba builds without printing when it does not find
[cups](#port-cups), and without netlink when the patch stops working, and says nothing in either case.

Keep the `pkg-config --exists` line too. Other ports build against those three files.

The service starts `smbd` only when somebody can share: the `sambashare` group has a member, a share
exists, or `smb.conf` has a section besides `[global]`. A member alone must be enough, because
`net usershare` needs a running `smbd` to make a share.

The service makes `/var/lib/samba/usershares` at every start, with mode 1770, because a package cannot
carry that mode. Without the directory every share from Dolphin fails. It makes the log directory too,
which `smbd` never does.

`--stop-grace 15` gives `smbd` time to close its clients' files.
