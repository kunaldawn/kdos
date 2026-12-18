## About
shadow is the set of programs that manage user accounts and passwords: `su`, `passwd`, `useradd`
and the other `user*` and `group*` programs, `chsh`, `chfn`, `newgrp`, `vipw`, `lastlog`,
`nologin`, and `newuidmap` and `newgidmap` with their library `libsubid`. It also owns
`/etc/login.defs`, the file of defaults that those programs and util-linux's `login` read.

On KDOS shadow is the only package that provides these names. util-linux is built without its own
`su`, `nologin`, `chsh` and `chfn` (see [util-linux](#port-util-linux)). The exception is `login`,
which is not shadow's: the recipe deletes shadow's copy. A console login ends with util-linux's
`agetty` handing over to [util-linux-login](#port-util-linux-login). That port is built against
PAM, the library through which a program checks a password using modules named in a
configuration file, and so it registers the login with elogind, the service that tracks login
sessions.

Every boxed application depends on `newuidmap` and `newgidmap`. The container engine runs them to
write a rootless container's user-namespace map, the table that says which user and group IDs
inside the container stand for which ones outside it. Both programs carry the setuid bit, a file
permission that makes a program run with its owner's rights whoever starts it. Without their
setuid bits no box starts
([setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries)).

The build links no PAM: [pam](#port-pam) is a `41_system` port, and `su` and `passwd` here check
`/etc/shadow`, the file that holds the password hashes, themselves.

## Flags
- `--disable-logind` — Leaves out the logind integration, the code `login` and `su` use to
  register a session. Upstream's default is on, and configure then stops unless it finds
  `libsystemd`, which is not a port. elogind is a `41_system` port, built after this one, and the
  login that registers a session is util-linux-login's, through `pam_elogind`.
- `--disable-rpath` — Embeds no run-time library search path in the installed programs.
- `--enable-lastlog` — Installs the `lastlog` program, which reports `/var/log/lastlog`, the
  record of each account's most recent login. util-linux's `login` writes that file. Upstream's
  default is off. The program needs the header `<lastlog.h>`, which musl, the C library KDOS
  uses, provides.
- `--with-bcrypt` — Accepts `BCRYPT` as the value of `ENCRYPT_METHOD` in `/etc/login.defs`, the
  key that chooses how a new password is hashed. The hashing itself goes through musl's
  `crypt()`, which implements bcrypt.
- `--without-yescrypt` — Does not offer `YESCRYPT`. musl's `crypt()` has no yescrypt, so a hash
  written with it could never be checked.
- `--without-libbsd` — Compiles shadow's own copies of `readpassphrase()` and `freezero()`
  instead of taking them from libbsd. Left at its default, configure looks for
  `readpassphrase()` in the C library or in libbsd and stops when neither has it. musl does not
  have it, and [libbsd](#port-libbsd) is a `41_system` port, not installed when this builds.
- `--without-libpam` — Checks passwords against `/etc/shadow` directly, with no PAM. PAM is built
  in a later phase. Also, `/etc/pam.d/other` denies everything, so a shadow tool built against
  PAM would need a service file of its own for every program.
- `--with-acl` — Copies POSIX ACLs, the per-file access lists that go beyond owner, group and
  others, along with the files when `useradd -m` fills a new home from `/etc/skel` and when
  `usermod -m` moves one. The copy uses `perm_copy_fd()` from [acl](#port-acl), and configure
  also needs `<attr/error_context.h>` from [attr](#port-attr). Because the flag is named, a
  missing header or library stops configure instead of dropping the feature.
- `--with-btrfs` — Lets `useradd` create a home directory as a btrfs subvolume
  (`--btrfs-subvolume-home`, or `BTRFS_SUBVOLUME_HOME` in `login.defs`). The installer can put
  the root on btrfs ([kinstall](../../../../docs/kdos/04-programs/kinstall.md)).
- `--without-audit`, `--without-selinux`, `--without-tcb` — Builds in no Linux audit records, no
  SELinux labels and no per-user `tcb` shadow files. None of the three libraries is in the tree.
- `--with-group-name-max-length=32` — Refuses group names longer than 32 characters. This is
  upstream's default value, stated.
- `shadow_cv_maildir=none`, `shadow_cv_mailfile=none` — Compiles in no mail spool directory and
  no mailbox file name. Without these two settings configure picks them itself: the first of
  `/var/mail`, `/var/spool/mail`, `/usr/spool/mail` and `/usr/mail` that exists in the build
  root, and the first of `Mailbox`, `mailbox`, `Mail`, `mail` and `.mail` that exists in the
  builder's home. The tools fall back to those compiled-in names whenever `login.defs` names
  neither. With `no-mail-spool.patch` (see Notes) that fallback would bring back the mailbox the
  image has no directory for.
- `CPPFLAGS=-I/usr/include/utmps`, `LIBS="-lutmps -lskarnet"` — Builds against
  [utmps](#port-utmps), so the programs that read or write login records see the same ones `who`
  and `last` read. musl's own `utmpx` functions are stubs, functions that exist but do nothing;
  see [Login records](../../../../docs/kdos/03-architecture/boot-and-init.md#login-records).

## Notes
`no-mail-spool.patch` comments out `MAIL_DIR` in `/etc/login.defs`, and `MAIL_FILE` stays
commented, so no tool keeps a mailbox. Nothing on KDOS delivers local mail and the image has no
spool directory. With the line in place `useradd` prints `Creating mailbox file: No such file or
directory` for every account it makes, and `userdel -r` prints `mail spool
(/var/spool/mail/<user>) not found` for every one it removes.

`useradd`'s compiled `CREATE_MAIL_SPOOL` is `yes`, and no configure switch changes it. With no
`MAIL_DIR` it creates no mailbox all the same. The base file system's `/etc/default/useradd` sets
the key to `no`, so `useradd -D`, which prints the defaults, reports what `useradd` does.

`private-homes.patch` sets `HOME_MODE 0700` in `/etc/login.defs`, so every home that `useradd -m`
and `newusers` create is readable by its owner alone. That is the mode the installer gives its own
account. An account made by System Settings, AccountsService or Plasma Setup goes through
`useradd -m` and gets it too. Without the key, `useradd -m` and `newusers` take the mode from
`UMASK 022`, and every other account can read the new home. `UMASK` itself is left at `022`,
because `pam_umask` applies the same key to every login, and `077` there would make every file a
user writes unreadable to the groups they share.

The `/etc/default/useradd` that ships in the base file system sets `GROUPS=audio`. `useradd` adds
that group to every account it makes without `-r`, so an account made by System Settings,
AccountsService or Plasma Setup gets PipeWire's real-time limits like the installer's.
`useradd -G` replaces that list instead of adding to it. That is why
[accountsservice](#port-accountsservice) is patched to add an administrator's `wheel` with
`usermod -a` after the account exists.

`build.sh` ends by setting mode 4755 on `newuidmap` and `newgidmap` itself. `make install` sets
the bit already, unless shadow is configured `--with-fcaps` to rely on file capabilities instead.
Repeating it means no configure change can leave the two without it. A file capability would not
survive kpkg's package archive, which is written without extended attributes
([setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries)).
`kdos doctor` checks the two bits, because losing them is silent until a box fails to start.

The hash that `passwd` and `chpasswd` write is set by `ENCRYPT_METHOD` in `/etc/login.defs`. The
installed file leaves that line commented out, so they use shadow's built-in choice, SHA-512.
Setting it to `BCRYPT` works because of `--with-bcrypt`. `YESCRYPT` is taken for an invalid
value, with a warning, and SHA-512 is used instead.

The recipe deletes `/usr/bin/login` and `/etc/login.access`, the access table that only shadow's
`login` reads. util-linux-login installs `/usr/bin/login` and names shadow in `replaces`, so it
takes the path over in a tree whose installed shadow package still holds it.
