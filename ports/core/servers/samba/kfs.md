## About

Samba implements SMB, the file- and printer-sharing protocol of Windows. With it a KDOS machine can
share folders and printers with other computers, and open what they share. A Windows laptop, a
phone or a network printer often speaks SMB and nothing else.

KDOS builds the file and print server, `smbd`, with the client tools and libraries:

- `smbclient`, the command-line client;
- `libsmbclient`, the library that [gvfs](#port-gvfs), [kodi](#port-kodi) and [vlc](#port-vlc)
  use to open `smb://` addresses;
- `ntlm_auth`, which [libsoup3](#port-libsoup3) tries for NTLM sign-on.

The Active Directory domain controller, domain membership and winbind are not built.

The package carries a service script, `83_samba`. It runs `smbd` under the supervisor,
[`ksvc`](../../../../docs/kdos/06-reference/glossary.md#ksvc), only once some account can share. A
machine where nobody shares therefore listens on nothing. At each start the script works through
these steps:

1. It skips itself while `/etc/samba/smb.conf` is missing or empty.
2. It creates `/var/log/samba` and `/var/cache/samba`. `smbd` never makes its log directory, and
   without it writes nothing but the supervisor's log. `testparm`, Samba's configuration checker,
   reports a missing cache directory as an error until `smbd` has first written there.
3. It creates `/var/lib/samba/usershares`, owned by root with group `sambashare` and mode 1770.
   This is the `usershare path` that `smb.conf` names. `net usershare`, the command behind
   Dolphin's Share tab, writes each share into it. A package cannot carry that mode, and without
   the directory every share fails, so the script makes it at every start, whether or not `smbd`
   then runs.
4. It starts `smbd` if any one of these holds, and otherwise prints
   `[SKIP] samba: no account shares folders`:
   - the `sambashare` group has a member in `/etc/group`;
   - the usershare directory holds a share. A share is a regular file, not a symbolic link
     (`smbd` refuses one), whose name does not begin with `:` (`net usershare` writes each share
     through a `:tmp` file it then renames);
   - `smb.conf` has a section other than `[global]`.

A group member is enough on its own, because nobody can make a share while `smbd` is down.
`net usershare add` turns every name in a share's access list, Dolphin's `Everyone` among them,
into a security identifier (SID), the identifier Windows gives each account and group. It does
that by asking the local `smbd` (`source3/utils/net_usershare.c`), and fails when there is none
to ask.

An account that Dolphin's Share tab has just added to the group starts the server without a
reboot. At that account's next login [kded-kdos](#port-kded-kdos) asks
[kdos-powerd](#port-kdos-powerd) to run this script's `start`.

The script passes `supervise --stop-grace 15`. On a stop, `smbd` then has fifteen seconds to end
its per-client children and close their open files before the supervisor sends `SIGKILL`, the
signal that ends a process at once. The default is five. Other machines reach the server once the
firewall's `smb` name is opened (see
[Opening a service](../../../../docs/kdos/02-user-guide/administration.md#opening-a-service)).

## Flags

- `export XSLTPROC="xsltproc --maxdepth 10000"` — Raises the nesting limit of `xsltproc`, the
  tool that builds the manual pages from their DocBook sources. `smb.conf.5` nests the DocBook
  templates deeper than libxslt's default limit of 3000, so the task would stop on "potential
  infinite template recursion" with every binary already built. waf, Samba's build system, takes
  `XSLTPROC` from the environment and splits it as a command line, so the limit is raised here
  rather than in the source.
- `--enable-fhs` — Lays files out by the Filesystem Hierarchy Standard, the usual Linux directory
  layout. Samba refuses `--prefix=/usr` without it ("Don't install directly under /usr or
  /usr/local without using the FHS option"), and its own layout would put everything under
  `/usr/private`, `/usr/var` and the like.
- `--with-piddir=/run/samba`, `--with-privatedir=/var/lib/samba/private`,
  `--with-logfilebase=/var/log/samba` — Say where Samba keeps its PID files, its private databases
  (the password database and secrets) and its logs.
- `--with-lockdir=/var/lib/samba/lock` — Sets Samba's lock directory. The package carries it,
  owned by root with mode 0755. The FHS default, `/var/lock/samba`, is in `/run/lock`, which every
  user can write to. Any Samba client run before `smbd`, `net usershare` from Dolphin's Share tab
  among them, would make that directory and its `msg.lock` directory as its own user. `smbd`
  refuses a `msg.lock` that is not root's (`messaging_init_internal` in
  `source3/lib/messages.c`) and exits at every start. In a directory only root can write to, a
  client makes nothing and still works. `smbd` opens the lock databases with
  `TDB_CLEAR_IF_FIRST`, so their contents do not outlive the server, and a directory on the disk
  rather than a tmpfs (a filesystem held in memory) is safe across a reboot.
- `--bundled-libraries='!talloc,!tdb,!tevent,ALL'` — Chooses which of the libraries inside Samba's
  source are built from that copy. talloc, tdb and tevent come from their ports
  ([talloc](#port-talloc), [tdb](#port-tdb), [tevent](#port-tevent)), and every other library
  Samba carries (ldb among them, which is not a port) is built from its own copy. Because the
  three are named outright, a missing system library is a configure error and not a quiet switch
  to the bundled copy.
- `--without-ad-dc` — Builds no Active Directory domain controller. What remains is the file
  server, the client tools and the libraries.
- `--without-ldb-lmdb` — Builds ldb without its LMDB backend, which exists for the domain
  controller's database. Samba does not drop it on its own: without the switch it stops with "ldb
  build (unless --without-ldb-lmdb) requires lmdb 0.9.16 or later".
- `--without-ads`, `--without-ldap` — Build no Active Directory membership, and no LDAP, which in
  Samba serves the domain-member and `ldapsam` account backends.
  [openldap](#port-openldap) is in the build root, and its presence must not switch them on.
- `--without-winbind` — Builds no `winbindd`. `ntlm_auth` still installs, but it signs on only from
  winbindd's cached credentials, so libsoup's attempt with it fails and libsoup answers NTLM
  itself (see [Networking](../../../../docs/kdos/02-user-guide/administration.md#networking)).
- `--without-pam` — Builds without PAM, the system's pluggable sign-in modules. There is no
  `pam_winbind` module (winbind is not built either) and no PAM account and session checks in
  `smbd`, whose `obey pam restrictions` setting then has nothing to call. SMB clients are still
  checked against Samba's own password database, which `smbpasswd` writes.
- `--without-systemd` — Builds no systemd notification or units, because KDOS has no systemd (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).
- `--with-acl-support` — Builds POSIX ACL support, through [acl](#port-acl). An ACL (access
  control list) gives a file permissions for more users and groups than its owner and group.
  Without it a Windows client cannot change a file's permissions, and its security tab is
  read-only.
- `--without-quotas` — Builds no disk quota support.
- `--with-libunwind` — Uses libunwind for Samba's crash backtraces, the list of function calls
  that led to a crash. [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library
  KDOS uses, has no `execinfo.h` (`backtrace()` is a glibc extension). Without libunwind the fault
  handler cannot print a backtrace, and configure stops rather than choose. The probe wants
  `libunwind-generic.pc` and `libunwind.h`, which come from
  [libunwind-nongnu](#port-libunwind-nongnu).
- `--without-lttng`, `--without-fam`, `--without-dmapi`, `--without-winexe`,
  `--disable-glusterfs`, `--disable-cephfs` — Leave out LTTng tracing, FAM file notification,
  DMAPI, `winexe` (which needs a MinGW cross compiler), GlusterFS and CephFS. None of these is a
  port, and each switch keeps Samba from deciding by what happens to be installed.
- `--without-kernel-keyring` — Builds no support for the kernel keyring. The keyring stores
  Kerberos credentials, and there is no realm to join.
- `--with-regedit` — Builds `samba-regedit`, the curses registry editor, on [ncurses](#port-ncurses).
- `--with-shared-modules='vfs_io_uring,!vfs_snapper'` — Adds one module to the list Samba builds
  and strikes another. `vfs_io_uring` is named because Samba otherwise builds it only when
  pkg-config finds liburing; named, a missing [liburing](#port-liburing) fails the build instead
  of leaving the module out silently. `vfs_snapper` is struck because it talks to snapperd over
  D-Bus, snapper is not a port, and left in the default list it makes D-Bus a configure-time
  requirement.
- `--disable-spotlight` — Builds no Spotlight search. Its one real backend queries an
  Elasticsearch server.
- `--enable-cups` — Builds printing through CUPS, so a `[printers]` share can offer Windows
  clients every queue the local [cups](#port-cups) has. waf answers a missing libcups by building
  without printing, so the `config.h` check after configure fails the build instead.
- `--disable-iprint` — Builds no Novell iPrint, which uses the same library.
- `--enable-avahi` — Advertises shares over mDNS (multicast DNS), which announces names and
  services on the local network, with [avahi](#port-avahi), so a file manager on another machine
  finds them without a typed address.
- `--disable-rpath`, `--disable-rpath-install` — An `RPATH` is a library search path recorded
  inside a binary. The first flag leaves the `RPATH` out of the binaries in the build tree. The
  second leaves the `RPATH` to the library directory, `/usr/lib`, out of the installed files.
  `--disable-rpath-private-install` is not given, so installed files keep their `RPATH` to
  Samba's private libraries in `/usr/lib/samba`.
- `--nopyc`, `--nopyo` — Install no compiled Python bytecode for Samba's Python modules.

## Patches

- `musl-netlink.patch` — Makes two of Samba's configure-time compile tests, the ones for Linux netlink and rtnetlink in `source3/wscript`, pass on musl. With the patch, each test includes `<sys/socket.h>` instead of `<bits/sockaddr.h>`, and each supplies its own `main()` with `addmain=False`, so the headers are included at file scope rather than inside the `main()` waf otherwise wraps around the test. `<bits/sockaddr.h>` is a glibc header that musl does not have, so on musl both unpatched tests fail and Samba builds without `HAVE_LINUX_RTNETLINK_H`, which `source3/lib/addrchange.c` needs to follow changes to the machine's addresses over netlink.

## Notes

After `configure`, `build.sh` searches `bin/default/include/config.h` with `grep` for `HAVE_CUPS`
and for `HAVE_LINUX_RTNETLINK_H`, and stops when either is missing. The second is the proof that
the patch took effect.

Three lines after the install tidy and check the package:

- `rm -rf "$PKG/run" "$PKG/var/run"` drops the runtime directories the install creates. `/run` is
  a fresh tmpfs at every boot.
- The lock directory is installed with an explicit `install -d -m 755`, so its mode does not
  depend on the installer's umask, the setting that removes permission bits from new files.
- The `pkg-config --exists` line fails the build unless the `ndr_standard`, `samba-util` and
  `smbclient` pkg-config files were installed. These are the ones the client library's consumers
  build against.

Samba's build system, waf, is Python run at build time. That is why [python3](#port-python3) is in
the `depends` of a C program. waf also builds inside the source tree.
