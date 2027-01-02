## Notes
`--without-systemd` makes the udev rule start the daemon itself. That rule is the only thing that
starts usbmuxd, and `postinstall.sh` creates the `usbmux` account it drops to.
