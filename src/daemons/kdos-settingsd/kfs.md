## About

`kdos-settingsd` is the root daemon that sets the machine's name, clock, time zone, locale, keyboard
and encrypted DNS. KDE asks for the first five through interfaces that systemd defined, and KDOS has no
systemd. What it writes and who may call it is in
[The daemons](../../../docs/kdos/04-programs/daemons.md#kdos-settingsd).

## Notes

- **Ship no D-Bus activation file.** An early caller would make the bus start a second, unsupervised
  copy. `/etc/init.d/43_settingsd.sh`, from `fs/`, starts the daemon.
- **Keep systemd's polkit action ids.** `plasma-setup`'s rule and the Date & Time page name them.
- **Link [basu](#port-basu) and nothing else.** It all runs as root.
- **A layout change must also rewrite `/etc/xdg/kxkbrc`.** KWin reads it before `xkb.conf`. Without it
  the lock screen types another layout than the login screen, and a password can fail.
- **Copy every console keymap to the ESP.** The initramfs reads it there to type a disk passphrase.
- **Take a console keymap from `libkbase`'s table, never from the layout's name.** kbd's bare `de` has
  no umlauts.
- **Write `/etc/locale.conf` with no quotes or comments.** SDDM passes lines on as they stand.
- **Start the DNS proxy before pointing NetworkManager at it**, and stop it after. Lookups fail in between
  otherwise.
