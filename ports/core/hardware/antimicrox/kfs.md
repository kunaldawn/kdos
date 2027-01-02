## About

AntiMicroX turns a gamepad into a keyboard and mouse. It maps buttons, sticks and triggers to keys,
mouse movement or macros, for a game without controller support or for driving the desktop from across
the room.

## Flags

- `-DWITH_X11=OFF`, `-DWITH_XTEST=OFF` — Leave out the X11 key sender and switching profiles by active
  window, which do nothing on Wayland.
- `-DINSTALL_UINPUT_UDEV_RULES=OFF` — [kdeconnect](#port-kdeconnect)'s udev rule already opens
  `/dev/uinput` to the person at the desk.

## Notes

Keep `kdeconnect` in `runtime`. Keys are sent through `/dev/uinput`, and without kdeconnect's rule the
program exits with "Could not find a valid uinput device file".
