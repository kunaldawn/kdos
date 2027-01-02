## About

Avahi finds and announces services on the local network, such as printers, with no server to set up.
[CUPS](#port-cups) finds driverless printers through it, and [gvfs](#port-gvfs),
[geoclue](#port-geoclue) and [mumble](#port-mumble) use it too. `/etc/init.d/45_avahi.sh` starts the
daemon.

## Flags

- `--with-distro=none` — configure stops when it cannot tell the distribution; KDOS has its own init
  script.
- `--with-systemdsystemunitdir=no` — install no unit files.
- `--with-xml=expat` — otherwise the first XML parser found is used.
- `--with-avahi-priv-access-group=wheel` — who may change the host name over D-Bus; the default,
  `netdev`, is not a group on KDOS.
- `--disable-gtk3` — GTK 3 depends on CUPS, which depends on Avahi.
- `--disable-python` — no Python programs, so `avahi-browse` shows service types by their raw names.
- `--enable-compat-libdns_sd` — the Bonjour interface, which mumble needs; off by default.

## Notes

- The source is a tag archive without `configure`, so `autoreconf -fi` comes first.
- `build.sh` removes `/run` and `/var/run`, which the package lint refuses, and the two `.service`
  files that would announce an SSH server.
- The daemon exits when it cannot take its name on the system bus, so `45_avahi` must start after
  `40_dbus`.
- The port is on the 0.9 release candidates, because no 0.8 release has their security fixes.
  CVE-2025-59529 is open upstream: a local user can use up the daemon's file descriptors.
