## About

Flatpak installs and runs sandboxed applications that carry their own libraries. They come from remotes
such as Flathub; KDOS sets up none, and Discover's settings page adds Flathub. They are installed for
one person, under `~/.local/share/flatpak`.

## Flags

- `-Dsystem_bubblewrap=bwrap`, `-Dsystem_dbus_proxy=xdg-dbus-proxy`, `-Dsystem_fusermount=fusermount3`
  — Use the ports, not private copies.
- `-Dsystem_helper=disabled` — Builds no root helper, so only root can install for the whole system.
- `-Dwayland_security_context=enabled` — Tags each Wayland connection, which is how KWin knows a
  Flatpak and refuses it the window list, screen capture and fake input.

## Notes

- **Even minor versions (1.18) are stable.** Odd ones are previews.
- **Ship no `/var/lib/flatpak`.** A repository there without its configuration file makes every command
  fail.
- **`build.sh` deletes the systemd generators**, which are installed even with systemd disabled.
  `/etc/profile.d/flatpak.sh` sets `XDG_DATA_DIRS` instead. Two tools that need systemd or
  introspection data go too.
- **The programs name `/usr/etc`**, which a sandbox's `/etc` links to, so they are on the allowlist in
  `kdos-kpkg`'s `lint.c`.
