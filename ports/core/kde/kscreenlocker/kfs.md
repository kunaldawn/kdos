## About

KScreenLocker is the Plasma lock screen: the library [kwin](#port-kwin) links and the program that
draws the unlock screen.

## Flags

- `-D KSCREENLOCKER_PAM_SMARTCARD_SERVICE=disabled` — with the face and security-key switches: KDOS has
  no PAM stack for them.

## Notes

`KSCREENLOCKER_PAM_PASSWORD_SERVICE` must name the file `build.sh` writes, `/etc/pam.d/kde`. Without it
PAM uses `/etc/pam.d/other`, and nobody can unlock.

Only PAM's auth phase runs, so a session module such as `pam_kwallet5` does nothing in `kde`.

The theme comes from plasma-workspace, which depends on this port and so cannot be in `depends`.
