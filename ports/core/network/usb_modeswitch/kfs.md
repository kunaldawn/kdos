## About

usb_modeswitch turns a USB mobile-broadband stick from a disk into a modem. Many sticks first show
up as a small CD-ROM or disk that holds the maker's Windows software, and become a modem only
when the computer sends a certain message. On Windows the software sends it; here this program
does. [modemmanager](#port-modemmanager) then sees the modem.

You do not run it. The udev rule of [usb-modeswitch-data](#port-usb-modeswitch-data) matches the
stick's USB ID when it is plugged in and runs `/usr/lib/udev/usb_modeswitch`. That script starts
`usb_modeswitch_dispatcher`, which looks up the stick's message and calls the program
`/usr/sbin/usb_modeswitch` with it.

[`/etc/usb_modeswitch.conf`]{.idx} holds the two switches you may want: `DisableSwitching=1`
leaves every stick a disk, and `EnableLogging=1` writes `/var/log/usb_modeswitch_<port>` for each
stick. A file in `/etc/usb_modeswitch.d/` named for a stick's ID, such as `12d1:1446`, takes the
place of the shipped message. The options are in `usb_modeswitch(1)`; see also
[Mobile broadband](../../../../docs/kfs/16-wiki/mobile-broadband.md).

## Flags

- `install-script` — Installs the dispatcher as the Tcl script it is written in.
  [tcl](#port-tcl) is on every image because [tk](#port-tk) needs it. Upstream's other targets
  link an interpreter into the program.
- `UDEVDIR=$PKG/usr/lib/udev` — The directory udev looks in for a program a rule names without a
  path.

## Notes

- **The switch outlives the udev event.** The dispatcher waits for the stick to come back, for up
  to 20 seconds, in the background. eudev leaves a rule's child process running. Upstream's
  systemd unit exists because systemd's udev kills it, and no unit is installed here.
- **`libusb` detaches the disk's driver.** The kernel's `usb-storage` holds the stick until the
  program takes the interface from it, so a file manager may show the disk for a moment.
- The two packages have separate versions. The data is released more often, so a new stick usually
  needs only a bump of usb-modeswitch-data.
