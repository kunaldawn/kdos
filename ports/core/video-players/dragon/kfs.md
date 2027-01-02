## About

Dragon Player is KDE's simple video player. It plays through
[qt6-qtmultimedia](#port-qt6-qtmultimedia). [haruna](#port-haruna) is the player that opens videos
by default.

## Notes

- **`app-id.patch`** gives the desktop entry the window's real name; without it the panel does not
  match the two.
- **[kio-fuse](#port-kio-fuse)** is in `depends` for run time. Without it a video on `sftp:` or
  `smb:` does not open.
