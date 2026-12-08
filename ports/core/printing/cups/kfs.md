## About
CUPS is the print system: the software that takes a document from an application and gets it
printed. It has four parts:

- the `cupsd` scheduler, the background program that holds the queues (a queue is a printer you
  can send jobs to);
- `libcups`, the library that every printing application links;
- the `lp`, `lpstat` and `lpadmin` commands;
- the filters and backends that carry a job to a printer.

On KDOS it prints to driverless (IPP Everywhere) printers, which need no driver written for the
model, and it discovers them through [avahi](#port-avahi). Plasma's print-manager manages its
queues; see [Printing](../../../../docs/kdos/02-user-guide/administration.md#printing).
`/etc/init.d/80_cups.sh` runs `cupsd -f` under supervision.

## Flags
- `-Wl,-z,stack-size=8388608`, added to `LDFLAGS` — asks the linker to record an 8 MiB stack in
  each program's `PT_GNU_STACK` header. The stack is the memory a thread uses for its function
  calls, and 8 MiB is the size a thread gets by default on glibc. KDOS uses the musl C library,
  which gives each new thread 128 KiB unless that header asks for more, and libcups starts every
  thread with default attributes (`_cupsThreadCreate`). `cupsd` adds a driverless printer on such
  a thread: it connects to the printer, resolves its `.local` name through Avahi
  (`local-names-through-avahi.patch`) and builds the PPD, the file that describes the printer,
  from the printer's attributes, all on that one stack. CUPS's `Makedefs` puts `LDFLAGS` on its
  programs (`cupsd`, the commands, backends and filters) and not on `libcups.so`, so the size
  reaches no program that only links the library. `readelf -lW /usr/sbin/cupsd` shows it as the
  `GNU_STACK` entry's `0x800000`.
- `--with-menudir=/usr/share/applications` — installs the desktop entry of the CUPS web
  interface in the standard place, with `--with-icondir=/usr/share/icons` for its icons.
- `--with-logdir=/var/log/cups` — sets where `cupsd` writes its logs. Together with
  `--with-docdir=/usr/share/cups` (the web interface's pages) and `--with-rundir=/run/cups` (its
  run-time state), it states the paths rather than letting configure derive them from the prefix.
- `--with-domainsocket=/run/cups/cups.sock` — sets the local socket that clients reach the
  scheduler on. The init script creates `/run/cups` before it starts `cupsd`.
- `--with-cupsd-file-perm=0755` — sets the mode `make install` gives `cupsd`. Upstream's default
  is `0700`, which only the owner can read. The
  [package lint](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)
  refuses that, because a file that is not readable by everyone must be a credential on its
  allowlist.
- `--with-cups-user=lp` — runs filters and backends as the user `lp`, in group `lp`
  (`--with-cups-group=lp`). Both are in `fs/etc/passwd` and `fs/etc/group`.
- `--with-system-groups="lpadmin root"` — lets members of `lpadmin`, and root, manage printers:
  `/etc/cups/cups-files.conf` says `SystemGroup lpadmin root`. Without the switch configure picks
  the groups it finds in the build root's `/etc/group`, so the result would follow the build
  machine. The `kdos` account is in `lpadmin`, which is the authority print-manager acts with.
  `root` is there because `cupsd` grants an administrative request only to a member of a system
  group, and root's own group is `root`: with `lpadmin` alone, `sudo lpinfo -v` and `sudo lpadmin`
  are answered `Forbidden`. `lpadmin` stays first, because the first group owns the local root
  certificate.
- `--enable-acl` — links [acl](#port-acl). With it `cupsd` gives every system group after the
  first, `root` here, read access to its local root certificate with a POSIX ACL, a permission
  list that can name more than one group.
- `--enable-dbus` — sends job and printer events on the system D-Bus, the message bus that
  programs on one machine talk over. `--with-dbusdir=/usr/share/dbus-1` names where the bus
  configuration goes.
- `--enable-pam` — authenticates web interface and `lpadmin` requests through PAM, the system's
  login-checking framework. `build.sh` writes `/etc/pam.d/cups`, which checks the password with
  `pam_unix`.
- `--enable-libpaper` — takes the default paper size from [libpaper](#port-libpaper).
- `--with-dnssd=avahi` — discovers and shares printers with DNS-SD, the way devices announce
  services on a local network, through Avahi's API.
- `--enable-libusb` — builds the USB backend through [libusb](#port-libusb).
- `--enable-raw-printing` — accepts jobs sent as raw data, which are passed to the printer
  without filtering. It is the default.
- `--enable-relro` — links CUPS's programs and libraries with `-Wl,-z,relro,-z,now`.
- `--with-tls=gnutls` — encrypts IPP connections with [gnutls](#port-gnutls).
- `--with-optim` — sets the optimisation flags CUPS compiles both its C and its C++ with. It is
  given the tree's `CFLAGS` with `-std=gnu11` removed, because that standard is valid for C only
  and `g++` warns about it on every C++ file; see
  [C flags handed to the C++ compiler](../../../../docs/kdos/05-developer/build-troubleshooting.md#c-flags-handed-to-the-c-compiler).
- `--without-rcdir` — installs no System V init scripts, because the init script is KDOS's own.
- `--without-systemd` — installs no systemd units, and with `--with-ondemand=no` builds no
  socket-activation support, which would start `cupsd` only when something connects. KDOS has
  [no systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd),
  so `cupsd` runs all the time while the service is enabled.

## Patches
Each patch's own `Subject:` line names what it changes; the background is here.

`local-names-through-avahi.patch` lets CUPS find a printer by its `.local` name. It gives
`httpAddrGetList()`, the lookup every libcups client connects through, a second way to resolve a
host name in the mDNS `.local` domain. musl has no NSS, the plug-in name lookup that glibc has,
so no nss-mdns module answers such a name for `getaddrinfo()`, and every printer that DNS-SD
discovers is named by one. Without the patch `cupsd` refuses to add a discovered driverless
printer with `Unable to connect to <host>.local:8631: Name does not resolve`, although Avahi
resolved the service.

When `getaddrinfo()` fails for a name ending in `.local` (or `.local.`), the patch asks the
Avahi daemon through `avahi-client`, which libcups already links under `--with-dnssd=avahi`. It
waits at most two seconds, and returns the address with the port asked for. An IPv6 link-local
answer carries the interface it came on as its scope. `cupsd`, the `ipp` backend, `lpadmin`,
`lpstat`, cups-browsed and Plasma's printer settings then all resolve `.local` names.

A lookup that `getaddrinfo()` answers, and every name outside `.local`, is unchanged. With the
Avahi daemon down the second lookup fails at once and the original error stands.

`no-idle-exit.patch` removes the `IdleExitTimeout` line from the `cupsd.conf` that `make install`
writes. The scheduler knows that directive only when it is built for on-demand starts, which
`--with-ondemand=no` turns off. With the line in place every start of `cupsd` logs `Unknown
directive IdleExitTimeout` in `/var/log/cups/error_log`. No configure switch leaves it out:
`--with-idle-exit-timeout=no` still writes it, as `IdleExitTimeout 0`.

`submission-timeout.patch` is upstream's commit 6c61d23 on the 2.4.x branch, made after 2.4.20:
the fix for CVE-2026-107885 (GHSA-hhw5-qqmc-p6rg). Without it the scheduler expires no
incomplete job while any client holds a Send-Document request open, so one client keeps every
incomplete job alive for as long as it likes. With it, an open Send-Document defers a job's
expiry only until the job's `MultipleOperationTimeout` has run out.

Of the other advisories repology matches against 2.4.20, none is in this source. CVE-2008-1033
is in Mac OS X 10.5's scheduler and CVE-2009-0032 in Mandriva's packaging, both given an
unbounded range. CVE-2022-26691's range is written in Apple's version numbers (below 499.4);
CUPS fixed it in 2.4.2.

The 2.4.x branch holds further fixes past 2.4.20 that are not carried here; a release past
2.4.20 carries all of them, and this patch with them.

## Notes
`build.sh` installs into the staging directory `$PKG`, where the package is collected, with
`make BUILDROOT=$PKG install`. `BUILDROOT` is the prefix every install path in CUPS's `Makedefs`
is built on; it defaults to `$(DSTROOT)$(DESTDIR)`, so setting it directly stages the same tree.

After the install `build.sh` tidies the staged tree:

- It removes `/tmp`, `/run` and `/var/run` from the package. They are tmpfs, a filesystem held
  in memory, at run time, and the lint refuses them.
- It sets `/var/cache` and `/var/spool` to `0755`.
- It makes every staged file writable by its owner.

The configuration files under `/etc/cups` and the backends under `/usr/lib/cups/backend` keep the
restricted modes CUPS gives them; both paths are on the lint's allowlist of files that need not be
world-readable.

The installer enables the service by default. A person who turns printing off in the installer
gets `/etc/service.disabled/cups`, and `service enable cups` turns it back on.
