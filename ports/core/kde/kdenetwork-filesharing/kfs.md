## About

kdenetwork-filesharing lets you share a folder with other computers from the file manager. It adds
two pages to the file properties dialog of Dolphin and of every other program that opens files
through [KIO](../../../../docs/kdos/06-reference/glossary.md#kio), KDE's file access library:

- Share shares a folder over SMB, the file-sharing protocol Windows uses. The share is a Samba
  usershare: Samba is the SMB server, and a usershare is a share that an ordinary user defines
  without editing the server's configuration. The page also chooses which users may read or write
  the folder, sets the user's Samba password and adds the user to the usershare group.
- Access Control edits the Windows ACL of a file on an SMB mount. An ACL (access control list) is
  the list of who may do what with the file.

## Flags

- `-D USE_SYSTEMD=OFF` — Builds the plugin without its systemd client. Upstream's default is on,
  and the plugin then offers to enable and start `smb.service` through `org.freedesktop.systemd1`,
  the D-Bus name of systemd's service manager. No KDOS machine serves that name (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager)).
- `-D SAMBA_INSTALL=OFF` — With `-D CMAKE_DISABLE_FIND_PACKAGE_PackageKitQt6=ON`: removes the
  plugin's offer to install Samba through PackageKit when Samba is missing. PackageKit is a
  service that installs packages for desktop programs, and it is not a port.
  [samba](#port-samba) is in `depends`, so it is never missing.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_net=ON` — With `-D CMAKE_REQUIRE_FIND_PACKAGE_testparm=ON`:
  makes Samba's `net` and `testparm` commands requirements of the configure, the step in which
  CMake checks what the system provides. Upstream finds them as run-time packages only, but the
  plugin reads the usershare settings through `testparm` and creates every share with
  `net usershare`, so it does nothing without them.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. kpkg, the
  KDOS package tool, keeps only English in a package, so it would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Silences the warnings that CMake prints for the project's own developers.

## Notes

The configure requires [qcoro](#port-qcoro), with its Core, DBus and Quick parts.

A share exists only where Samba is configured for usershares. The plugin reads the
`usershare path` setting from `smb.conf`, Samba's configuration file, through `testparm`. Adding a
share fails until all of these are true:

- the directory that setting names exists;
- it is owned by the usershare group and has the sticky bit set, the permission that lets only a
  file's owner delete it from a shared directory;
- the user belongs to the group.

The package installs none of that configuration. The image does:

- `/etc/samba/smb.conf` carries the usershare settings, and `/etc/group` the `sambashare` group;
- [samba](#port-samba)'s service script makes `/var/lib/samba/usershares` at every boot.

A share can be made only while `smbd`, Samba's server program, runs. `net usershare add` turns
every name in the share's ACL into a SID, the identifier Windows uses for a user or group, and it
does that by asking the local `smbd`. The plugin's `Everyone` and the user's own name are among
those names. Two things start `smbd`:

- the service script starts it at boot once `sambashare` has a member;
- at the first login of an account the Share tab has just added to the group,
  [kded-kdos](#port-kded-kdos) asks [kdos-powerd](#port-kdos-powerd) to start it.

Other machines reach a share only through TCP port 445. The shipped firewall keeps that port
closed until its `smb` service is opened (see
[The firewall](../../../../docs/kdos/02-user-guide/administration.md#the-firewall)).

Setting the Samba password and joining the group go through a KAuth helper that runs as root:
`smbpasswd` from [samba](#port-samba) and `/usr/sbin/usermod` from [shadow](#port-shadow). KAuth
is the KDE framework that runs a small helper program as root for one privileged action. Both
actions are `auth_admin`, so a first share asks for an administrator's password twice:

1. **Make Me a Group Member** (`org.kde.filesharing.samba.addtogroup`). The user then logs out and
   in again; a restart is not needed, whatever the tab says.
2. **Set Samba password** (`org.kde.filesharing.samba.createuser`).

Homes are mode 0700, which keeps every other user out of them, so the tab then offers
**Fix Permissions**, which lets others pass through the home folder to reach the shared one.

The page announces new shares over the D-Bus interface of Avahi, the service that advertises and
finds services on the local network, so [avahi](#port-avahi) is in `depends` for run time.
