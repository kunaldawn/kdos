## About

AccountsService lets a program list the people who have an account on the machine, and read or
change each account's properties: real name, avatar, language, account type and password.

It has two parts. `accounts-daemon` is a daemon, a program that runs in the background, and it
runs as root. It answers to the name `org.freedesktop.Accounts` on the system bus, the
machine-wide D-Bus channel that programs use to send each other requests. `libaccountsservice` is
the client library that a program can link to call the daemon. The daemon keeps what `/etc/passwd`
has no field for in `/var/lib/AccountsService/users/<user>`, and each avatar in
`/var/lib/AccountsService/icons/<user>`.

KDOS carries it because the desktop uses the service, not because a port needs the library to
link. The callers talk to the daemon over D-Bus:

- System Settings' Users page and the portal's account dialog read and change accounts through it.
- SDDM, the login screen, shows the avatar it stores.

The daemon asks [polkit](#port-polkit), the service that decides who may do a privileged action,
before every change. You may change your own account from the active session. Changing another
account needs an administrator.

The daemon is installed as `/usr/lib/accounts-daemon`. The boot script
`/etc/init.d/44_accounts.sh` starts it under
[`ksvc`](../../../../docs/kdos/06-reference/glossary.md#ksvc), which restarts it if it exits.

## Flags

- `--libexecdir=/usr/lib` — Installs the daemon as `/usr/lib/accounts-daemon` instead of under
  `/usr/libexec`. That is the path the init script starts.
- `-Delogind=true` — Links `libaccountsservice` against `libelogind`, the library of
  [elogind](#port-elogind), instead of `libsystemd`. The client library reads the login sessions
  through the `sd-login` interface to tell which of the listed users are logged in. The daemon
  does not link it. The build requires one of the two libraries, and only elogind is a port.
- `-Dadmin_group=wheel` — Names the group that makes an account an administrator. The daemon uses
  it in two places: when it reports an account's type, and when System Settings switches a user
  between Standard and Administrator and the daemon changes the membership. `wheel` is the group
  that `sudo` and the polkit rules already treat as administrators on KDOS. Left empty, configure
  guesses the group from marker files of other distributions in the build root.
- `-Dwtmpfile=/var/log/wtmp` — Names the login history file the daemon watches to update each
  account's last-login time. It is the path [utmps](#port-utmps) writes. Left empty, configure
  looks for `WTMPX_FILENAME` or `_PATH_WTMPX` and finds neither in the headers of
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS uses. It then
  falls back to FreeBSD's `/var/log/utx.log` and stops unless that file exists in the build root.
  The daemon reads the file through the C library's `utmpx` functions. On musl those functions
  are stubs, which do nothing, so last-login times stay empty.
- `-Dsystemdsystemunitdir=no` — Installs no systemd unit, the file that tells systemd how to
  start a service. Left empty, configure stops unless it finds systemd's `pkg-config` file.
- `-Dlibxcrypt=false` — Hashes the passwords set through the daemon with the C library's
  `crypt_r` function instead of libxcrypt, which is not a port. musl's `crypt` writes SHA-512
  hashes, the same hashes `passwd` and `pam_unix` write here.
- `-Dintrospection=false`, `-Dvapi=false` — Generates no GObject introspection data and no Vala
  bindings for `libaccountsservice`. Both let other programming languages use the library. Every
  consumer in the tree reaches the service over D-Bus, and none loads the GIR (the introspection
  data) or compiles against the VAPI (the Vala binding).
- `-Ddocbook=false`, `-Dgtk_doc=false` — Builds neither the HTML reference of the D-Bus interface
  nor the API reference. Upstream has no manual page.
- `-Dtests=false` — Builds no tests. They need the `mocklibc` subproject, which meson would try
  to download, and a KDOS build has no network.

## Patches

`useradd-default-groups.patch` changes how the daemon creates an administrator. Unpatched, it runs
one command, `useradd -G wheel`. Patched, it runs two: `useradd -m -c <name> -- <user>` and then
`usermod -a -G wheel -- <user>`.

The reason is the file `/etc/default/useradd`. Its `GROUPS=` list names the groups every new
account joins, and on KDOS that list is how a new account joins `audio`, the group that carries
PipeWire's real-time limits. `useradd`'s `-G` option replaces that list; it does not add to it.
Without the patch, an account that System Settings makes as a Standard user would join `audio`
and one made as an Administrator would not.

Changing an account's type later keeps the membership. The daemon rewrites it with `usermod -G`,
adding or dropping `wheel` alone, so `audio` stays.

The upstream option `-Dextra_admin_groups=audio` is not the fix, because the daemon takes those
groups away again when an administrator is made Standard. Not proposed upstream: a distribution
without `GROUPS=` sees no difference.

## Notes

**The recipe deletes the D-Bus activation file.** The build installs
`/usr/share/dbus-1/system-services/org.freedesktop.Accounts.service` and has no option to leave it
out. An activation file tells the bus which program to start when a caller asks for a name that
nobody holds yet. On KDOS `44_accounts.sh` already supervises `accounts-daemon`. With the file in
place, a caller that asked for the name before the supervised daemon held it would make the bus
start a second, unsupervised daemon. Whichever of the two lost the name would exit. If the
supervised one lost, it would be restarted every five seconds without ever getting the name.

**The daemon sets its own directory modes.** `/var/lib/AccountsService/users` must be mode 0700
and `icons` 0775. The package cannot carry those modes, because `kpkgadd` creates every directory
0755. `accounts-daemon` creates both directories itself as it starts and sets their modes with
`chmod`. It refuses to start if it cannot.

**The version comes from the directory name.** The project's version comes from the script
`generate-version.sh`. Outside a git checkout, the script reads the version from the name of the
source directory, `accountsservice-<version>`. `kpkg` unpacks into exactly that name. A build
from a directory with any other name stops at `meson setup` with "Version unknown".

**Why gettext is a dependency.** [gettext](#port-gettext) is in `depends` for `msgfmt`, which
merges the translations into the polkit policy file. The build also installs message catalogues,
the files that hold a program's translated text, and the
[language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)
removes them.
