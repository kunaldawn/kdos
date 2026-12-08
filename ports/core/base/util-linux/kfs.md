## About
util-linux is the collection of Linux system programs that are not part of coreutils. You use
them to mount disks, partition them, read the kernel's messages and log in on a text console. It
holds two kinds of thing:

- Programs: `mount` and `umount`, `blkid`, `fdisk` and `sfdisk`, `losetup`, `swapon`,
  `switch_root`, `agetty` and `sulogin`, `dmesg`, `lsblk`, `setpriv`, `last`, `wall`, `kill` and
  many more.
- Libraries that other software links: `libblkid`, `libmount`, `libuuid`, `libfdisk`,
  `libsmartcols` and `liblastlog2`.

KDOS relies on these programs at boot:

- The [initramfs](../../../../docs/kdos/06-reference/glossary.md#initramfs), the small system the
  kernel runs first, copies `switch_root`, `mount`, `umount`, `losetup`, `dmesg`, `setsid` and
  `blkid`. It checks that each one is util-linux's
  ([Tools that must be util-linux's](../../../../docs/kdos/03-architecture/boot-and-init.md#tools-that-must-be-util-linuxs)).
- `agetty` answers every login on a text console.
- Single-user mode is `sulogin`, which asks for root's password on the console.
- Service scripts such as `86_kiwix-serve.sh` drop privileges with `setpriv`.

Many ports depend on its libraries, among them [python3](#port-python3), [glib](#port-glib),
[eudev](#port-eudev), [e2fsprogs](#port-e2fsprogs) and [lvm2](#port-lvm2).

The build leaves out every program that another package owns on KDOS. `su`, `nologin`, `chsh` and
`chfn` belong to [shadow](#port-shadow). `login` belongs to
[util-linux-login](#port-util-linux-login), a second build of this tarball that runs once PAM, the
library programs use to authenticate a user, is installed. Leaving them out matters because kpkg
refuses to install a path that a second package already claims
([Who owns a file](../../../../docs/kdos/03-architecture/packaging.md#who-owns-a-file)).

## Flags
- `--disable-chfn-chsh`, `--disable-login`, `--disable-nologin`, `--disable-su` — Build none of
  these programs. shadow installs `chfn`, `chsh`, `nologin` and `su`, so util-linux's copies would
  collide with its files. The `su` on the image is shadow's alone
  ([setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries)).
  `login` needs PAM. PAM is a `41_system` port, so it is not installed when this `30_foundation`
  port builds. [util-linux-login](#port-util-linux-login) builds `login` from this tarball in
  `41_system`.
- `--disable-runuser` — Build no `runuser`. Like util-linux's `su` and `login`, it needs PAM, which
  is a `41_system` port. Without the flag, configure would build it or skip it depending on
  whether PAM happened to be installed.
- `--enable-setpriv`, `--with-cap-ng` — Build `setpriv` against [libcap-ng](#port-libcap-ng).
  `setpriv` runs a program with other user and group IDs, capabilities and securebits. The
  init scripts of `kiwix-serve`, `kolibri` and `llama-server` start their daemons through it, and
  so do the init scripts that server ports such as [postgresql](#port-postgresql) and
  [ngircd](#port-ngircd) install. Because the flags are named, a missing libcap-ng stops
  configure rather than dropping the program.
- `--disable-pylibmount`, `--without-python` — Build no Python binding for libmount.
  [python3](#port-python3) depends on util-linux, so it cannot be installed when this port builds.
- `--without-systemd`, `--without-systemdsystemunitdir` — Leave out `libsystemd` journal and
  session support, and install no unit files. KDOS has no systemd
  ([No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).
- `--without-udev`, `--disable-libmount-udev-support` — Do not ask `libudev` for device properties
  in `lsblk`, `findmnt` and `libmount`. [eudev](#port-eudev), which provides `libudev`, depends on
  util-linux and is built after it. With these flags, `lsblk` and `findmnt` read labels, UUIDs and
  file system types by probing the device through `libblkid`.
- `--with-libz` — Link zlib. It is the one library `fsck.cramfs` and `mkfs.cramfs` require, and
  configure leaves both programs out without it.
- `--with-btrfs` — Let `libmount` take btrfs's default subvolume into account when it matches a
  mounted btrfs file system against an `fstab` entry. The installer can put the root on btrfs.
  Because the flag is named, a missing `<linux/btrfs.h>` stops configure.
- `--with-readline` — Give the `fdisk` and `sfdisk` prompts line editing, through
  [readline](#port-readline).
- `--with-ncursesw` — Build the terminal programs that use curses (`cfdisk`, `more`, `ul`,
  `setterm`, `irqtop`) against the wide-character ncurses. Because the flag is named, a missing
  ncursesw stops configure.
- `--enable-liblastlog2` — Build `liblastlog2` and `lastlog2`, the login-time database kept in
  SQLite, through [sqlite](#port-sqlite).
- `--disable-pam-lastlog2` — Build no PAM module for lastlog2, because PAM is not built yet.
- `--without-libmagic` — Do not link libmagic into `more`. `more` uses libmagic only to decide
  that a file is not text. Without it, `more` recognises ELF and a.out headers itself and pages
  everything else.
- `--without-econf`, `--without-user` — Leave out libeconf configuration parsing and libuser
  remote `chsh`. Neither library is in the tree.
- `--disable-asciidoc`, `--disable-poman` — Generate no manual pages with asciidoctor and no
  translated ones with po4a. The release tarball carries the pages already built, and they are
  installed as they are.
- `--disable-nls` — Install no message catalogues, the files that hold translated messages. The
  programs print their messages in English only.
- `--disable-makeinstall-chown` — Change no ownership during `make install`: no `chgrp tty` and
  `chmod g+s` on `wall`, and no `chown root:root` on `mount` and `umount`. `wall` is installed as
  an ordinary program, mode 755, so it writes only to terminals its caller may already write to.
  `write`, the other program the hook would touch, is off by upstream's default and is not built.
- `--disable-makeinstall-setuid` — Do not make `mount` and `umount` setuid, which would run them
  with root's privileges whoever starts them. Removable media go through
  [udisks2](#port-udisks2) instead, and these two programs are on the list of what is deliberately
  not setuid
  ([setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries)).
- `CPPFLAGS=-I/usr/include/utmps` — Compile against the `<utmpx.h>` of [utmps](#port-utmps)
  instead of the one in [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library
  KDOS uses. musl's login-record functions are stubs. With utmps' header, `agetty`, `last` and
  `utmpdump` read and write real login records. `make` and `make install` are both given
  `LIBS="-lutmps -lskarnet"`, which name the utmps library and the skalibs it is built on.

## Patches
- `utmps-paths.patch` — In `include/pathnames.h`, when utmps' `<utmpx.h>` is the one included, redefines `_PATH_UTMP` as utmps' `UTMPX_FILE` (`/run/utmps/utmp`) and `_PATH_WTMP` as `/var/log/wtmp`. musl's `<paths.h>` puts both under `/dev/null/`, a path that cannot exist. Programs that write login records are not affected, since utmps sends their records to its daemons whatever file they name. `last` and `lslogins` open the history file themselves, and with musl's path they find none.

## Notes
`blkid`, `losetup` and `switch_root` live in `/usr/sbin`. `$PATH` searches `/usr/bin` first, so a
second copy of any of them under `/usr/bin` would run in place of util-linux's. The one exception
is the initramfs, which copies them by full path.

`agetty` prints an issue file, the text shown before the login prompt. Built against musl, it has
no issue-directory support, since musl has no `scandirat()`, and that build reads no issue file
unless `--issue-file` names one. The `agetty` command lines in `/etc/inittab` and `kdos-dm`
therefore pass `--issue-file /etc/issue`.
