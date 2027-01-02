## About

[Pluggable Authentication Modules]{.idx}: the library through which SDDM, `login`, `sudo`, `vlock`,
the lock screen and polkit check a password. This port also writes the shared stacks that other
service files include. shadow is built without it.

## Flags

- `-D elogind=disabled`, `-D logind=disabled` — [elogind](#port-elogind) is built after this port
  and installs `pam_elogind.so` itself.
- `-D pam_unix=enabled` — Make a build without the password module an error.

## Notes

- **`unix_chkpwd` must be setuid root.** meson installs it `0755`. Without the bit, the lock screen
  and `vlock` refuse every password.
- **Keep all five `system-*` stacks.** An `include` of a missing one fails with "Permission denied",
  and only syslog names the file.
- **Every login includes `system-login`.** Without it a login has no session bus, no audio and no
  `allow_active` rights. `pam_turnstile` comes before `pam_elogind`. Both lines are `-optional`, so
  a missing module stops no login.
- **Hashes are SHA-512.** musl's `crypt()` has no `yescrypt`; naming it makes every password change
  fail.
- **`other` denies** a service with no file of its own.
- **`/usr/lib/systemd`** is installed whatever the options say, and the lint refuses it.
