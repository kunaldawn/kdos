## About
GNU coreutils is the everyday command line: `ls`, `cp`, `mv`, `install`, `sort`, `stat`, `date`,
`df` and the rest, each installed as a program of its own.

KDOS has no multi-call userland, meaning no single program that answers to many command names and
stands in for all of them. Every one of these names on the image is therefore GNU's. That matters
for building: every configure script and `build.sh` meets the behaviour upstream build systems were
written against
([The base userland](../../../../docs/kdos/03-architecture/packaging.md#the-base-userland)).

Coreutils is built twice. `10_bootstrap` cross-compiles the same source with no optional
libraries ([Coreutils](#03-bootstrap-062-coreutils)). This port rebuilds it natively in the first
run of `30_foundation`, with GMP, ACLs, extended attributes, capabilities and utmps, and takes
over the files the bootstrap installed.

## Flags
- `FORCE_UNSAFE_CONFIGURE=1` — Let configure run as root. Its `mknod` test stops with "you should
  not run configure as root" unless this is set. KDOS has to set it because
  [kpkg](../../../../docs/kdos/06-reference/glossary.md#kpkg), the KDOS package manager, builds
  every port as root inside the [chroot](../../../../docs/kdos/06-reference/glossary.md#chroot).
- `fu_cv_sys_stat_statvfs=n` — Answer configure's `statvfs` check with "no", so `df` and `stat -f`
  use `statfs`. The `statvfs` of
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS uses, keeps only
  32 bits of the file system id, and `stat -f -c %i` would print an id no other tool agrees with.
- `--disable-nls` — Install no message catalogues, the files that hold a program's messages in
  other languages. The programs speak English only.
- `--without-openssl` — Use gnulib's own digest code in `md5sum`, `sha256sum`, `cksum` and the
  other checksum programs, and in `sort --random-sort`. Left at its default, `auto-gpl-compat`,
  configure takes those hashes from OpenSSL's `libcrypto` whenever it finds OpenSSL 3 or later.
- `--without-selinux` — No SELinux contexts in `ls -Z`, `cp --context` and the rest.
- `--with-libgmp` — Build `expr` and `factor` against [gmp](#port-gmp), the library for arithmetic
  on numbers of any size. The flag also stops configure if GMP is missing, rather than letting it
  build the two programs against gnulib's smaller arbitrary-precision copy.
- `--enable-acl` — Preserve POSIX ACLs in `cp -a`, `cp --preserve` and `mv` across file systems,
  through [acl](#port-acl), and let `ls -l` mark a file that carries one with `+`. An ACL, or
  access control list, grants permissions on a file to named users and groups beyond its owner and
  group.
- `--enable-xattr` — Preserve extended attributes in the same copies. These are named pieces of
  extra data a file system can attach to a file. Without the flag, the copies carry the data and
  drop the attributes without a message.
- `--enable-libcap` — Let `ls --color` colour files that carry file capabilities (the `ca`
  entry of `LS_COLORS`), through [libcap](#port-libcap). A file capability gives a program a
  specific part of root's privileges when it runs.
- `--enable-install-program=arch,hostname` — Also install `arch` and `hostname`. coreutils builds
  five programs only when asked for. The other three, `kill`, `uptime` and the multi-call
  `coreutils`, stay out, and have to: [util-linux](#port-util-linux) installs `kill` and
  [procps-ng](#port-procps-ng) installs `uptime`, and kpkg refuses a package that installs over a
  path another package owns.
- `CPPFLAGS=-I/usr/include/utmps`, `LIBS="-lutmps -lskarnet"` — Build `who`, `users` and `pinky`
  against [utmps](#port-utmps), so they read the login records its daemon keeps. musl's
  own utmp functions are stubs that report no one
  ([Login records](../../../../docs/kdos/03-architecture/boot-and-init.md#login-records)).

## Notes
The bootstrap build goes without five libraries: GMP, acl, attr, libcap and utmps. None of them is
in `build/fs` while `10_bootstrap` runs, so that build switches off the first four and passes no
utmps flags. The recipe's `depends` installs all five before this port in `30_foundation`.
