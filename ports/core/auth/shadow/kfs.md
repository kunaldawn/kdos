## About

`passwd`, `su`, `useradd` and the other account tools, and `newuidmap` and `newgidmap`, without
which no box starts. `login` comes from [util-linux-login](#port-util-linux-login), which registers
the session.

## Flags

- `--disable-logind` — configure would otherwise stop without `libsystemd`.
- `--without-libpam` — [pam](#port-pam) is built later, and its `other` stack denies every service
  with no file.
- `--without-libbsd` — Use shadow's own `readpassphrase()`; musl has none, and
  [libbsd](#port-libbsd) is built later.
- `--without-yescrypt` — musl's `crypt()` cannot check such a hash.
- `--with-btrfs` — Let `useradd` make a home as a btrfs subvolume.
- `--enable-lastlog` — Install `lastlog`, which is off by default.
- `shadow_cv_maildir=none`, `shadow_cv_mailfile=none` — Otherwise both are taken from the build
  root, and the mailbox is back.
- `CPPFLAGS=-I/usr/include/utmps` — With `-lutmps -lskarnet`, use [utmps](#port-utmps); musl's login
  records are stubs.

## Notes

- **setuid bits.** `build.sh` sets mode `4755` on `newuidmap` and `newgidmap`. Do not use
  `--with-fcaps`: kpkg's archive keeps no file capabilities, and the loss shows only when a box
  fails to start.
- **`useradd -G` replaces `GROUPS=audio`** of `/etc/default/useradd`. That is why
  [accountsservice](#port-accountsservice) is patched.
- **Home directories.** Keep `UMASK` at `022`. `pam_umask` reads the same key, so `077` would hide
  every file from shared groups.
- **No mail spool.** With `MAIL_DIR` set, `useradd` and `userdel` print an error for every account.
- **`login` and `login.access`** are deleted, because util-linux-login owns them.
