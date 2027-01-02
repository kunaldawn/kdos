## About

kdenetwork-filesharing adds the Share page to Dolphin's properties dialog, which shares a folder
through Samba.

## Flags

- `-D USE_SYSTEMD=OFF` — do not offer to start `smb.service`.
- `-D SAMBA_INSTALL=OFF` — do not offer to install Samba through PackageKit.

## Notes

The page needs what other parts of the image bring: the usershare settings in `/etc/samba/smb.conf`,
the `sambashare` group, and `/var/lib/samba/usershares`, which [samba](#port-samba)'s service script
makes. `net usershare add` also fails while `smbd` is not running; [kded-kdos](#port-kded-kdos) has
it started for a new member of the group.
