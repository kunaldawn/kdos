## About

Plasma Setup is the first-boot wizard of a machine installed with "Let the first person to start it
set it up (OEM)". It creates the first account, sets the keyboard, time zone, host name and Wi-Fi, and
does not run again.

## Flags

- `-D KDE_INSTALL_CONFDIR=/usr/share/kdos/xdg` — where KDOS keeps its defaults; the wizard reads
  `plasmasetuprc` by this path, which is compiled in.

## Notes

`/etc/init.d/62_plasma-setup.sh` does the work of the three systemd pieces `build.sh` deletes: it makes
the `plasma-setup` account and its home, and arms the automatic login at every boot until
`/etc/plasma-setup-done` exists. A change in those upstream files has to go into that script.

The groups in `plasmasetuprc-kdos-groups.patch` follow the `kdos` lines of `fs/etc/group`. Each one
must exist there, or the wizard cannot give them to the account.

`build.sh` also removes two pages: the language page, which has one language to offer, and the one
whose dark theme switch would replace the KDOS accent.

The pages change the system through [kdos-settingsd](#port-kdos-settingsd) and NetworkManager. The
Wi-Fi page loads [plasma-nm](#port-plasma-nm) at run time.
