## About

PowerDevil is Plasma's power manager: idle dimming and suspend, the lid and the power key, brightness
and the battery applet.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_DDCUtil=ON` — stop without [ddcutil](#port-ddcutil); the slider then
  moves only a laptop's own screen.

## Notes

KDOS's settings for it are outside the port. `/usr/share/kdos/xdg/powerdevilrc` makes the power button
shut down. `50-kdos.rules` refuses changes to the charge limits, which [tlp](#port-tlp) owns.
`70-kdos-i2c.rules` lets the `video` group reach external monitors.

[tlp-pd](#port-tlp-pd) provides the power profiles; without it the applet has no switch.
