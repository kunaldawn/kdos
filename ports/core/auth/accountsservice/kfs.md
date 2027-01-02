## About

`accounts-daemon` lists and changes the user accounts for other programs. System Settings' Users
page, the portal's account dialog and SDDM's avatars use it over D-Bus; every change goes through
[polkit](#port-polkit). `/etc/init.d/44_accounts.sh` starts it.

## Flags

- `-Delogind=true` — Link `libelogind`; the build needs it or `libsystemd`, which is not a port.
- `-Dadmin_group=wheel` — Name the administrators' group; left empty, configure guesses it from
  files in the build root.
- `-Dwtmpfile=/var/log/wtmp` — Name the login history; left empty, configure stops on musl.
- `-Dsystemdsystemunitdir=no` — Install no unit; left empty, configure stops without systemd.
- `-Dlibxcrypt=false` — Hash passwords with musl's `crypt_r`.
- `-Dtests=false` — The tests need a subproject meson would download.

## Notes

- **D-Bus activation file.** `build.sh` deletes it. With it, a caller that came early would make the
  bus start a second daemon, and the supervised one would be restarted for ever.
- **Source directory.** The version is read from the name `accountsservice-<version>`. In a
  directory with another name, setup stops with "Version unknown".
- **`audio` for administrators.** The patch is needed because `useradd -G` replaces the `GROUPS=`
  list of `/etc/default/useradd`. `-Dextra_admin_groups=audio` is no substitute: the daemon takes
  those groups away when an administrator becomes a standard user.
- **Last login times stay empty.** The daemon reads them through musl's `utmpx` stubs.
