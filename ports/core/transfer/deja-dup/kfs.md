## About
[Déjà Dup]{.idx} is a backup program with a window: you pick what to back up and where, and it
makes scheduled, encrypted backups. It is a GTK 4 and libadwaita front end, which means it draws
the interface and leaves the work to other programs. It stores nothing itself:

- [restic](#port-restic) writes and reads the backups.
- [rclone](#port-rclone) reaches the cloud locations.
- `fusermount3` from [fuse](#port-fuse) mounts a snapshot so you can browse it. It is setuid: it
  runs with root's rights whoever starts it.

Déjà Dup finds each of them by name when it runs. That is why all three are in `depends` though
none is linked. The passphrase is kept through libsecret, by whatever answers
`org.freedesktop.secrets`.

## Flags
- `-Dpackagekit=disabled` — Builds without PackageKit. Through PackageKit, Déjà Dup offers to
  install a missing backup tool from the distribution's repositories when it is needed. The
  option is `auto` upstream. KDOS turns it off because PackageKit is not a port, and kpkg
  installs packages here.

## Notes
- **Duplicity is not a port.** Upstream lists Duplicity as a run-time dependency for reading and
  writing existing Duplicity backups, and makes new backups with restic. Here every backup is a
  restic one, and a Duplicity backup made elsewhere cannot be restored. It is a row of
  [Features whose library has no port](../../../../docs/kdos/06-reference/known-gaps.md#features-whose-library-has-no-port).
- **The scheduler is not started by the session.** `build.sh` deletes upstream's
  `/etc/xdg/autostart/org.gnome.DejaDup.Monitor.desktop`, a file that asks the desktop to start a
  program at login. It names no `OnlyShowIn`, so Plasma would start
  `/usr/libexec/deja-dup/deja-dup-monitor` at every login, and that program activates dconf and
  four gvfs volume monitors even with "Back up automatically" off. Kup, the Backups page in
  System Settings, is the desktop's scheduled backup. "Back up automatically" backs up only while
  `deja-dup-monitor` runs. You can start it by hand, or add an autostart entry for it in System
  Settings' Autostart page. "Back Up Now" and restores work without it.
- **The menu icon.** Upstream installs the application icon as `org.gnome.DejaDup.svg` only.
  `build.sh` also renders 48, 64 and 128 pixel PNGs from it with `rsvg-convert`.
- **The menu entry is replaced.** `build.sh` writes its own menu entry over upstream's. The
  GtkApplication id, `org.gnome.DejaDup`, is the Wayland app_id and the `StartupWMClass`, the
  names that tie an open window to its menu entry. Two of upstream's lines are left out. One is
  `MimeType`, which claims the two OAuth callback URL schemes that a Google Drive or OneDrive
  location signs in through. The other is `DBusActivatable`; without it the launcher runs the
  program named in `Exec`. A Google Drive or OneDrive location needs a browser sign-in and a
  network; a local disk, a folder and a restic repository do not.
- **English only.** The help keeps its `C` pages, the untranslated ones, and every translated
  page is removed.
