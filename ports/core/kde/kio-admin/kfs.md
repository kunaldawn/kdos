## About

kio-admin lets you read and change files that belong to root from the file manager. It is the
`admin:/` KIO worker, the separate process that
[KIO](../../../../docs/kdos/06-reference/glossary.md#kio), KDE's file access library, runs to
reach that kind of address.

Dolphin's "Open as Administrator" action opens a folder as `admin:/path`. Every listing, read,
write, rename, permission change and delete under it is carried out by a helper running as root,
after polkit has authorised the user. polkit is the service that decides whether a user may carry
out a privileged action.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. kpkg, the
  KDOS package tool, keeps only English in a package, so it would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Silences the warnings that CMake prints for the project's own developers.

## Notes

The helper is `/usr/lib/libexec/kf6/kio-admin-helper`. It owns the name `org.kde.kio.admin` on
the system bus, the D-Bus message bus shared by the whole machine. Its D-Bus service file carries
`User=root` and no `SystemdService=` line, so [dbus](#port-dbus) starts it on the first call
through its setuid activation helper, a small program that runs with root's rights. The
`system.d` policy the package installs lets any user send to the helper's interfaces and only
root own the name.

Every call is checked against the polkit action `org.kde.kio.admin.commands`. The action is
`auth_admin_keep` for an active session: polkit asks for an administrator's password and keeps
the answer for a short while. It is `no` for an inactive session, with no `allow_any`, the polkit
setting that covers a caller outside any local session. Two conditions follow:

- It works only in a login that elogind, the service that tracks logins, registers as active.
- An authentication agent must be running to ask for the password. polkit-kde-agent-1 is that
  agent in the Plasma session.

Outside a session every request is refused. The agent is a session port, so it is not in this
port's `depends`.
