## About

iio-sensor-proxy publishes a machine's motion, light and proximity sensors on the system bus. KWin
rotates the screen by it and PowerDevil sets the brightness.

## Flags

- `-Dudevrulesdir=/usr/lib/udev/rules.d` — `udev.pc` says `/lib/udev`, outside `usr`.
- `-Dsystemdsystemunitdir=` — Empty: installs no systemd unit.
- `-Dssc-support=disabled` — No Qualcomm sensors, which only phones have.

## Notes

No D-Bus activation file exists, so an init script must start the daemon before the session. It
exits with status 0 when there is no sensor, so the script starts it only when udev reports one; the
supervisor would otherwise restart it for ever.
