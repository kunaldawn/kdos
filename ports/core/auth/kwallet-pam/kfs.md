## About

kwallet-pam opens your KDE wallet with the password you type at login. The wallet is KDE's
encrypted store of saved passwords, and [kwallet](#port-kwallet)'s `ksecretd` offers it to
programs as the Secret Service. With this port the Secret Service is unlocked without a second
prompt.

It is two pieces:

- `pam_kwallet5.so` is a PAM module for the login manager's stacks. PAM is the library that
  checks a password and sets up a login by running a list of modules, called a stack.
- `pam_kwallet_init` is a program that an XDG autostart entry runs once the session's
  environment exists.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips the interface translations. The source tarball carries
  none, so the switch changes nothing in this version. Every KDE recipe passes it, so a
  translation catalogue added upstream is skipped as well (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

**What the module does at login.** PAM calls a module once for each phase of a login. In the
`auth` phase the module only keeps the typed password for the session phase. It does nothing for
root or for an empty password. In the `session` phase it does four things:

- it salts and hashes the password;
- it forks, that is, it makes a copy of its own process;
- it starts the wallet daemon as the user, with the hash on a pipe;
- it exports the socket the daemon listens on as `PAM_KWALLET5_LOGIN`.

`pam_kwallet_init` later hands the session's environment to the waiting daemon over that socket
with [socat](#port-socat). That is why socat is in `depends`: it is needed at run time, and the
configure step only warns when it is missing.

**Which daemon it starts.** The path of the daemon is compiled into the module from
`KWALLETD_BIN_PATH`, which the configure step reads from KF6Wallet's CMake package:
`/usr/bin/ksecretd`. The first line of `build.sh` stops the build unless that program exists. A
module built against a kwallet without `ksecretd` would exec a missing file at every login and
unlock nothing.

**When it runs.** The module does nothing until a PAM stack names it. The login manager's stacks
carry `-auth optional pam_kwallet5.so` and `-session optional pam_kwallet5.so`. It reads only the
arguments `kdehome=`, `kwalletd=`, `socketPath=` and `force_run`. Its session phase runs only for
a graphical session, unless `force_run` is given. It recognises a graphical session from an X
display, or from `XDG_SESSION_TYPE` set to `wayland` or `x11`.

Two cases leave the wallet locked, and it then asks for the password on first use (see
[The security model](../../../../docs/kdos/03-architecture/security-model.md)):

- With no password at login (autologin) there is nothing to unlock with.
- Unlocking the screen locker runs no session phase.

**The systemd unit.** The install puts a systemd user unit, `plasma-kwallet-pam.service`, under
`/usr/lib/systemd`. `build.sh` removes the directory, since KDOS has no systemd (see
[No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager)).
The XDG autostart entry, `/etc/xdg/autostart/pam_kwallet_init.desktop`, does the same job.
