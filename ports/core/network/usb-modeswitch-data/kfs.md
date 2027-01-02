## About
The list of USB mobile-broadband sticks that first show up as a disk, and what to send each to make
it a modem. [usb_modeswitch](#port-usb_modeswitch) reads it, and the udev rule here starts it.

## Flags
- `files-install db-install` — Install the rule upstream ships. `install` would run a Tcl script to
  write it again.

## Notes
Upstream makes the rule from the list. A stick you add to `/etc/usb_modeswitch.d/` needs a udev rule
of its own.
