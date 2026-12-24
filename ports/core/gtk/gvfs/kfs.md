## About

GVfs is GIO's virtual filesystem. It lets any program that uses GIO, GLib's input and output
library, open `sftp://`, `smb://`, `dav://`, `ftp://`, `mtp://`, `gphoto2://`, `trash:///` and
`recent:///` locations as if they were local. Through it a GTK application's file chooser can
browse network shares and devices.

It is made of two kinds of program:

- A set of daemons, one per kind of location. A daemon is a program that runs in the background.
- Volume monitors, which list disks, phones and cameras.

The daemons start on demand over D-Bus, the message bus that desktop programs use to call each
other.

## Flags

- `XML_CATALOG_FILES=/etc/xml/catalog` — Names the XML catalogue libxml2 reads. A catalogue maps a
  web address onto a file that is already installed. With it, `xsltproc` finds the installed
  [docbook-xsl](#port-docbook-xsl) manual-page stylesheet by its URL when `-Dman=true` builds the
  manual pages, instead of trying to fetch it.
- `--libexecdir=lib/gvfs` — Install `gvfsd`, each `gvfsd-<backend>` and the volume monitors in
  `/usr/lib/gvfs`. The D-Bus service files and mount descriptions that start them are generated
  with this path.
- `-Dsystemduserunitdir=no`, `-Dtmpfilesdir=no` — Install no systemd user units and no tmpfiles
  configuration. Left empty, either one makes the configure ask pkg-config for systemd's directory
  and stop when systemd is not found. KDOS has no systemd (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager)).
- `-Dlogind=true` — Link the udisks2 volume monitor with [elogind](#port-elogind)'s
  `libelogind`. meson tries `libsystemd` first, which KDOS does not have. The monitor asks
  `sd-login` about its own process. When it runs in a user's login session, it lists only the
  drives udisks tags with that session's seat. A drive with no seat tag, or a process in no
  session, is treated as on its seat, so a single-seat machine shows every drive either way.
- `-Dbusy_processes_command=lsof` — Name the processes that keep a volume from unmounting with
  `lsof -t`, from [lsof](#port-lsof). It is upstream's default; the alternative is `fuser`.
- `-Dadmin=true` — Build the `admin://` backend, which opens files as root after a
  [polkit](#port-polkit) check, with [libcap](#port-libcap).
- `-Dafc=true` — Build iPhone and iPad file access over AFC, through
  [libimobiledevice](#port-libimobiledevice).
- `-Darchive=true` — Browse inside archives as folders, through [libarchive](#port-libarchive).
  Upstream marks the option deprecated and leaves it off.
- `-Dcdda=true` — Show audio CDs as folders of WAV files, through [libcdio](#port-libcdio) and
  [libcdio-paranoia](#port-libcdio-paranoia).
- `-Ddnssd=true` — Find network services announced over DNS-SD, through [avahi](#port-avahi).
- `-Dgphoto2=true` — Reach cameras over PTP, through [libgphoto2](#port-libgphoto2).
- `-Dhttp=true` — Build the `http://` and WebDAV backends, through [libsoup3](#port-libsoup3).
- `-Dmtp=true` — Reach phones and players over MTP, through [libmtp](#port-libmtp).
- `-Dsftp=true` — Build the SFTP backend, which runs the `ssh` of [openssh](#port-openssh).
- `-Dsmb=true` — Reach Windows and Samba shares and browse the network, through
  [samba](#port-samba)'s client library.
- `-Dudisks2=true`, `-Dgudev=true` — Build the volume monitor for local disks and removable media,
  through [udisks2](#port-udisks2), which needs gudev ([libgudev](#port-libgudev)).
- `-Dbluray=true` — Read a Blu-ray disc's title and icon for its volume, through
  [libbluray](#port-libbluray).
- `-Dfuse=true` — Build `gvfsd-fuse`, which exposes every GVfs mount as a directory under
  `$XDG_RUNTIME_DIR/gvfs`, so a program that does not use GIO can open its files. It needs
  [fuse](#port-fuse) 3.
- `-Dkeyring=true` — Store and look up passwords for network locations through
  [libsecret](#port-libsecret).
- `-Dlibusb=true` — Let the MTP backend interrupt [libusb](#port-libusb)'s event handling when a
  device is unmounted, so the backend's event thread can finish.
- `-Dgcrypt=true` — Build libgcrypt support. Only the AFP backends use it, and they are off, but
  turned on it makes [libgcrypt](#port-libgcrypt) a requirement of the configure.
- `-Dafp=false`, `-Dgoogle=false` — Build no Apple Filing Protocol and no Google Drive backends.
  Both are deprecated upstream and off by default. Google Drive needs libgdata and GNOME Online
  Accounts, neither of which is a port.
- `-Dgoa=false`, `-Donedrive=false` — Build no GNOME Online Accounts volume monitor and no
  OneDrive backend, which needs GOA and msgraph. Neither GNOME Online Accounts nor msgraph is a
  port.
- `-Dgcr=false` — Build no certificate prompts through gcr 4, which is not a port.
- `-Dnfs=false` — Build no NFS backend, which would use libnfs.
- `-Dwsdd=false` — Build no WS-Discovery backend, which finds Windows machines on the network by
  running the external `wsdd` daemon. `wsdd` is not a port.
- `-Ddevel_utils=false`, `-Dinstalled_tests=false`, `-Dunit_tests=false` — Build neither the
  development utilities nor the unit tests, and install no tests. All three are upstream's
  defaults.
