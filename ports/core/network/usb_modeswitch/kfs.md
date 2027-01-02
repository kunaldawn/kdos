## About
usb_modeswitch turns a USB mobile-broadband stick that shows up as a disk into a modem. The udev
rule of [usb-modeswitch-data](#port-usb-modeswitch-data) runs it. Settings are in
[`/etc/usb_modeswitch.conf`]{.idx}; see
[Mobile broadband](../../../../docs/kfs/16-wiki/mobile-broadband.md).

## Flags
- `install-script` — Install the dispatcher as its Tcl script. Other targets link an interpreter
  into it.
- `UDEVDIR=$PKG/usr/lib/udev` — Where udev finds a program that a rule names without a path.

## Notes
A new stick usually needs only a bump of usb-modeswitch-data.
