## About

Linux-PAM, the [Pluggable Authentication Modules]{.idx}, is the library that programs use to
check a password and set up a login. A program that links it does not do that work itself. It
hands the work to a list of modules, called a stack, which is configured under `/etc/pam.d`.
SDDM, util-linux's `login`, `sudo`, `vlock`, the lock screen and polkit all work this way, as do
the other programs that link the library.

On KDOS the stacks are short:

- `pam_unix` checks against `/etc/passwd` and `/etc/shadow`;
- `pam_limits` sets resource limits;
- for a login, `pam_turnstile` and `pam_elogind`, which come from [turnstile](#port-turnstile)
  and [elogind](#port-elogind);
- `sudo`'s file adds `pam_fprintd` for an enrolled finger.

Besides the library and modules, this port writes the shared stacks that other service files
include by name. shadow is built without PAM, so `su` and `passwd` read the shadow file
themselves.

## Flags

- `-D pam_unix=enabled` — Builds `pam_unix`, the module that checks a password against the shadow
  file, and makes it a setup error if it cannot be built. Every stack `build.sh` writes except
  `other` names it.
- `-D logind=disabled`, `-D elogind=disabled` — Take no session information from a logind, the
  service that tracks who is logged in, for `pam_issue`, `pam_limits` and `pam_timestamp`.
  elogind links `libpam` and is built after this port, so building pam against `libelogind`
  would be a dependency cycle. The module that registers a login with elogind, `pam_elogind.so`,
  is built by elogind itself.
- `-D audit=disabled`, `-D selinux=disabled`, `-D econf=disabled`, `-D pwaccess=disabled` — Leave
  out Linux audit logging, SELinux contexts, libeconf's configuration parsing and libpwaccess in
  `pam_unix`. None of their libraries is a port.
- `-D nis=disabled` — Leaves out NIS/YP lookups in `pam_unix`, which fetch accounts from a
  network server. Accounts are local.
- `-D pam_userdb=disabled` — Does not build `pam_userdb`, which checks passwords against a
  Berkeley DB, GDBM or NDBM file instead of the shadow file.
- `-D i18n=disabled` — Builds no translated messages. The English-only result is the
  [language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy).
- `-D docs=disabled`, `-D examples=false`, `-D xtests=false` — Build no manuals from DocBook, no
  example programs and no extended tests.

## Notes

- **`unix_chkpwd` is made setuid root here.** A setuid-root program runs as root whoever starts
  it. `unix_chkpwd` is how `pam_unix` reads a 0600 `/etc/shadow`, a file only root can open, on
  behalf of a caller that is not root. meson installs it 0755. Left that way it cannot open the
  file, and every check from a program running as the session user, such as the lock screen or
  `vlock`, is refused. It is one of the entries in
  [setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries).
- **The shared stacks.** `build.sh` writes `system-auth`, `system-account`, `system-session`,
  `system-password` and `system-login`. The service files of other ports include them by name:
  `sudo`'s, `kbd`'s `vlock`, polkit's `polkit-1`, util-linux's `login` and SDDM's. An `include`
  of a stack that is absent makes every call through that module type fail with
  `PAM_PERM_DENIED`, and only syslog names the file. With `system-account` missing, `sudo` reports
  "PAM account management error: Permission denied" and syslog has `_pam_load_conf_file: unable
  to open config for system-account`.
- **`system-login` is the stack every login includes.** It is the four `system-*` stacks plus two
  session modules. `pam_turnstile` creates `/run/user/<uid>` at the user's first login, starts
  the user's services and exports `XDG_RUNTIME_DIR` and `DBUS_SESSION_BUS_ADDRESS`.
  `pam_elogind` registers the login as a session on its seat, so the login is the active session
  that polkit's `allow_active` answers apply to. turnstile comes first, as in Chimera Linux's
  `system-login`. Both lines are `optional`, so a module that cannot be loaded does not fail the
  login, and both start with `-`, which tells PAM not to log the missing module. A system without
  either port therefore still logs in, with no runtime directory or no registered session. A
  login that skips this stack gets neither: no session bus, no audio and no `allow_active`
  grants.
- **`other` denies.** `other` is the stack PAM uses for a service with no file of its own. Here
  it refuses such a service, and `pam_warn` logs the attempt, so nothing authenticates against
  an empty stack.
- **New hashes are SHA-512.** `pam_unix` hashes through musl's `crypt()`, which knows DES, MD5,
  bcrypt, SHA-256 and SHA-512 and nothing else. Naming `yescrypt` in a `password` line makes
  `pam_unix` log "Algo yescrypt not supported by the crypto backend" and refuse every password
  change made through PAM.
- **`/usr/lib/systemd` is removed after the install.** meson installs `pam_namespace.service`
  whatever the options say, and the
  [package lint](../../../../docs/kdos/03-architecture/packaging.md#the-package-lint) refuses
  a package with that directory in it.
