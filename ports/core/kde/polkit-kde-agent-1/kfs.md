## About

The polkit KDE agent shows the password dialog you see when a program needs a password before it
may do something privileged. It is the Plasma session's polkit authentication agent.

[polkit](#port-polkit) is the service that decides whether a program may carry out a privileged
action. When a program asks it for an action whose policy is `auth_admin` (an administrator's
password) or `auth_self` (the user's own password), polkit asks the agent registered for the
caller's session. This agent shows the dialog and answers.

The agent registers for the session it is started in, so it serves every program in that login
session. Without an agent, such a request is refused.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the interface translation catalogues in `po/`.
  kpkg removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-Wno-dev` — Silences the CMake warnings that are meant for the project's own developers.

## Notes

The agent registers for `UnixSessionSubject(getpid())`, which means the login session that its
own process belongs to. polkit must therefore be able to map that process to a login session.
That needs polkit built with session tracking and a running `elogind`, the service that keeps
track of login sessions. When the lookup fails, the registration fails and the agent exits with
status 1. Every later `auth_admin` request in the session is then refused with no dialog.

`plasma_session` starts the agent from the XDG autostart entry
`/etc/xdg/autostart/polkit-kde-authentication-agent-1.desktop`, phase 0. An autostart entry is a
file that names a program for the desktop session to start at login. `plasma_session` runs the
entries in three phases, and phase 0 is the first.

The install also puts a systemd user unit under `/usr/lib/systemd`. The package lint refuses that
directory (see
[What the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)),
so `build.sh` removes it. The autostart entry carries `X-systemd-skip=true`, which tells a
systemd session to use the unit instead. A session started without systemd ignores the key and
runs the entry.

[polkit](#port-polkit) is in `depends` because the agent needs it at run time. The agent talks to
polkit's daemon over the system bus, and polkit's `polkit-agent-helper-1` checks the password.
