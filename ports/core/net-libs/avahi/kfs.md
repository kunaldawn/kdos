## About
Avahi lets the machines on a local network find each other's services, such as a printer, with
no server to set up. It is an mDNS/DNS-SD implementation. mDNS (multicast DNS) is name lookup
sent to every machine on the local network instead of to a name server, and DNS-SD is the
convention for announcing services over it.

`avahi-daemon` is a daemon, a program that runs in the background: it answers and sends
multicast DNS on the local network. Programs browse for and publish services through its D-Bus
API with `libavahi-client`. D-Bus is the message bus that programs on the system use to call each
other.

On KDOS, [CUPS](#port-cups), the printing system, uses Avahi to find driverless printers. Other
ports link it for service discovery too, among them [gvfs](#port-gvfs) and
[geoclue](#port-geoclue) through `libavahi-glib` and [mumble](#port-mumble) through the
`libdns_sd` compatibility library. The daemon is started by `/etc/init.d/45_avahi.sh` once the
system bus is up.

## Flags
- `--with-distro=none` — Install no distribution init script (the script that starts the daemon
  at boot). configure, the script that prepares the build, detects the distribution from a
  release file such as `/etc/arch-release`. When it finds none it stops with "Linux distribution
  autodetection failed", and `none` is the documented way past that. The daemon's start-up
  script is KDOS's own, under `fs/etc/init.d`.
- `--with-systemdsystemunitdir=no` — Install no systemd unit files, the files that tell systemd
  how to start a service. Without the flag, configure asks pkg-config for systemd's unit
  directory. KDOS has
  [no systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd).
- `--with-xml=expat` — Parse `.service` files in `/etc/avahi/services` with expat, an XML
  parsing library, and fail configure if it is missing. Without the flag, configure takes
  whichever of expat and bsdxml it finds first.
- `--with-avahi-user=avahi` — The account `avahi-daemon` drops to once it has started.
  `--with-avahi-group`, `--with-autoipd-user` and `--with-autoipd-group` name the rest. The names
  are `avahi` and `avahi-autoipd`, which upstream defaults to. The recipe states them so that
  the build matches the two accounts `postinstall.sh` creates.
- `--with-avahi-priv-access-group=wheel` — The group whose members the daemon's D-Bus policy lets
  call every method, `SetHostName` among them. Anyone else may browse, resolve and publish.
  Upstream's default is `netdev`, a Debian group KDOS does not have. With that default the
  policy would name a group that does not exist, and the bus would log the unknown group at
  every start. `wheel` is the group of the users who administer the machine.
- `--enable-dbus` — Build the daemon's D-Bus interface and `libavahi-client`, which talks to it.
  CUPS, gvfs, geoclue and the `libdns_sd` compatibility library all reach the daemon through
  `libavahi-client`.
- `--enable-gdbm` — Build `avahi-browse`'s lookup of human-readable service type names in a GDBM
  database (GDBM is a small key-and-value database library). configure stops if GDBM is missing.
- `--enable-glib` — Build `libavahi-glib`, the adapter that runs Avahi's callbacks on a GLib main
  loop, the loop a GLib program waits for events in. With `--enable-gobject` it also builds
  `libavahi-gobject`, its GObject wrapper.
- `--disable-qt3` — Build none of the toolkit front ends. That covers the Qt 3, Qt 4 and Qt 5
  main loop adapters (`--disable-qt4`, `--disable-qt5`) and the GTK 2 and GTK 3 libraries and
  programs (`--disable-gtk`, `--disable-gtk3`). The GTK 3 one cannot be built at all, because
  GTK 3 depends on CUPS, which depends on Avahi.
- `--disable-mono` — Build no Mono (.NET) bindings, and with `--disable-monodoc` no
  documentation for them. The tree has no Mono.
- `--disable-python` — Install none of Avahi's Python programs (`avahi-discover`,
  `avahi-bookmarks`) and, with `--disable-pygobject`, nothing that needs PyGObject.
- `--disable-introspection` — Generate no GObject introspection data for `libavahi-gobject`.
  That data describes a library so that other programming languages can call it.
- `--disable-libevent` — Build no `libavahi-libevent` main loop adapter. With the adapter on,
  configure would require [libevent](#port-libevent) through pkg-config.
- `--disable-libsystemd` — Do not link libsystemd. Through it the daemon would take its sockets
  from socket activation, where systemd opens them and hands them over, and report its state
  with `sd_notify`.
- `--disable-doxygen-doc` — Generate no API reference with Doxygen.
- `--enable-compat-libdns_sd` — Install `libdns_sd` and `dns_sd.h`, an implementation of Apple's
  Bonjour (mDNSResponder) client API on top of Avahi. Upstream leaves it off. KDOS turns it on
  because mumble's zeroconf support finds it as `avahi-compat-libdns_sd`.
- `--disable-compat-howl` — Build no compatibility library for the HOWL API. It is upstream's
  default.
- `--disable-tests` — Build no test or example programs. It is upstream's default.
- `--enable-libdaemon` — Link `avahi-daemon` against [libdaemon](#port-libdaemon) for its PID
  file, the file that records the running daemon's process number, and its signal handling. It
  is the default, and configure fails without libdaemon.

## Notes
`build.sh` runs `autoreconf -fi` first. The source is a tag archive from GitHub, not a release
tarball, and carries no generated `configure`, so the build has to generate the script itself.

After the install, `build.sh` changes three things in the staged tree, the directory the package
is made from:

- `/run` and `/var/run` are removed. Both are tmpfs, a file system kept in memory, on a running
  system, and the
  [package lint](../../../../docs/kdos/03-architecture/packaging.md#the-package-lint)
  refuses files there. The init script creates `/run/avahi-daemon` and gives it to `avahi`
  before it starts the daemon.
- `ssh.service` and `sftp-ssh.service` are removed from `/etc/avahi/services`, so a KDOS machine
  does not announce an SSH server on the local network.
- `/var/lib/avahi-autoipd` is created in the package and given to `avahi-autoipd` by
  `postinstall.sh`. It is that account's home and the directory `avahi-autoipd` chroots into,
  which means the program makes it the only part of the file system it can see.

With `--disable-python` the service type database `service-types.db` is not generated, because
upstream builds it with a Python script. `avahi-browse`, built with GDBM, then finds no database
and prints each service's type as the raw DNS-SD string.

`postinstall.sh` creates the two system accounts in the root being installed into. The daemon
exits at once if it cannot claim `org.freedesktop.Avahi` on the system bus, which is why
`45_avahi` starts after `40_dbus`.

The port is on the 0.9 release candidates because they carry the security fixes no 0.8 release
has. Repology, a site that tracks package versions, matches a list of advisories against 0.9rc5
for being below 0.9. Of those:

- CVE-2023-38469 to CVE-2023-38473 were fixed in 0.9-rc1;
- CVE-2025-68276, CVE-2025-68468, CVE-2025-68471 and CVE-2026-24401 were fixed in 0.9-rc3;
- CVE-2026-34933 was fixed in 0.9-rc4.

CVE-2025-59529 is open upstream. The simple-protocol socket, `/run/avahi-daemon/socket`, accepts
connections past its documented limit of 50 clients, so a local user can exhaust the daemon's
file descriptors. The fixes offered (upstream pull requests 808 and 975) are unmerged and not
carried here, and neither Alpine nor Fedora patches it. The socket is local only, so the
exposure is a denial of service by a user already logged in.
