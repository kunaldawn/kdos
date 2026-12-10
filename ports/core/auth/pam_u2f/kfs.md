## About

pam_u2f lets a FIDO2 or U2F security key (a YubiKey, a SoloKey, a Nitrokey) answer a PAM
authentication: a touch of the key, optionally with its PIN, in place of a password or as a second
factor after one. The package is the module `/usr/lib/security/pam_u2f.so` and `pamu2fcfg`, which
registers a key for an account. It talks to the key through [libfido2](#port-libfido2).

It is in no PAM stack. Installing it changes no login, no `sudo` and no lock screen; an
administrator adds the line to the stack they choose. The steps, and what a mistake there costs,
are in [Administration](../../../../docs/kdos/02-user-guide/administration.md#a-security-key-for-sudo).

## Flags

- `--with-pam-dir=/usr/lib/security` — Install the module where [pam](#port-pam) looks for
  modules and every other KDOS PAM module is. configure's default on Linux is Debian's
  `/lib/x86_64-linux-gnu/security`, where PAM would never find it.
- `--sysconfdir=/etc` — The module's optional configuration file is `/etc/security/pam_u2f.conf`,
  which the manual page names.
- `--enable-man` — Install `pam_u2f(8)` and `pamu2fcfg(1)`. The tarball carries both pages
  already built, but built with the release machine's configuration directory,
  `/usr/local/etc/security`, so `build.sh` deletes them before `configure` and `make` rebuilds them
  from their asciidoc sources with `a2x`, from [asciidoc](#port-asciidoc), naming `/etc/security`.
- `--disable-static` — No static archive of the module, which nothing links.

## Notes

A key registered with `pamu2fcfg` is bound to the origin `pam://<hostname>` unless `-o` names
another. Changing the machine's hostname afterwards makes every registered key fail until
`origin=` on the PAM line names the old one, or the keys are registered again.

The module reads `~/.config/Yubico/u2f_keys` as the authenticating user, so the file has to be
readable by its owner and nobody else needs to read it. A system-wide file named with
`authfile=` and an absolute path is read as root instead.

Reaching the key needs nothing extra: udev gives FIDO devices to `dialout`, a group of the `kdos`
account (see
[The device groups and the udev rules](../../../../docs/kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules)),
and `sudo` and the login run the module as root.
