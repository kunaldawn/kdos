## About

polkit decides whether a caller may do a privileged action. elogind, NetworkManager, udisks2,
AccountsService and the KDE helpers ask it. KDOS's own rules are in `fs/`; see
[polkit and the authentication agent](../../../../docs/kdos/03-architecture/security-model.md#polkit-and-the-authentication-agent).

## Flags

- `-Dpam_prefix=/etc/pam.d` — Put the service file beside the stacks of [pam](#port-pam).
- `-Dos_type=lfs` — Make that file include the four `system-*` stacks; left empty, all four lines
  include `system-auth`.
- `-Dsession_tracking=elogind` — Without sessions, every check gets the `allow_any` answer, and the
  person at the machine is refused.

## Notes

- **D-Bus activation file.** `build.sh` deletes it. ModemManager asks for polkit early; the bus
  would start a second `polkitd`, and the supervised one would be restarted for ever.
- **`turnstile-session.patch`.** Programs the session bus starts, such as KRunner, run in
  [turnstile](#port-turnstile)'s session, which has no seat. Without the patch they are refused and
  no password is asked for.
- **systemd files.** The build installs units, `sysusers.d` and `tmpfiles.d` whatever the options
  say. `build.sh` deletes them, and `postinstall.sh` makes the `polkitd` account. Without the
  account the daemon is not started.
- **`--libexecdir` is ignored.** `polkitd` is in `/usr/lib/polkit-1/`, where `41_polkitd.sh` starts
  it.
