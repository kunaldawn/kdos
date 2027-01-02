## About

[Déjà Dup]{.idx} makes encrypted backups from a GTK 4 window. It finds [restic](#port-restic),
[rclone](#port-rclone) and `fusermount3` from [fuse](#port-fuse) when it runs, so they are in
`depends` though nothing links them.

## Flags

- `-Dpackagekit=disabled` — PackageKit is not a port.

## Notes

- **`build.sh` deletes the autostart entry of `deja-dup-monitor`.** Plasma would run it at every
  login, and it starts dconf and four gvfs monitors even with automatic backups off. Without it
  "Back up automatically" does nothing until the user starts the monitor. Kup is the desktop's
  scheduled backup.
- Duplicity is not a port, so a backup made with it elsewhere cannot be restored.
- The desktop entry is replaced. Upstream's claims the sign-in URLs of Google Drive and OneDrive and
  sets `DBusActivatable`.
