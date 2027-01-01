## About

usb-modeswitch-data is the list of USB mobile-broadband sticks that first show up as a disk, and
what to send each of them to make it a modem. [usb_modeswitch](#port-usb_modeswitch) reads it.

- `/usr/share/usb_modeswitch/` holds one small text file for each USB ID.
- `/usr/lib/udev/rules.d/40-usb_modeswitch.rules` starts the switch when a stick with one of those
  IDs is plugged in.

## Flags

- `files-install db-install` — Installs the udev rule upstream ships and the list. The `install`
  target would first write the rule again when it is missing, with a Tcl script.

## Notes

Upstream generates the rule from the list, so a stick you add to `/etc/usb_modeswitch.d/` by hand
needs a udev rule of its own as well.
