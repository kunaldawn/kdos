## Notes

`--disable-x11` is required: the configure stops without `xrandr.pc`.

`build.sh` deletes upstream's udev rule, and `fs/etc/udev/rules.d/70-kdos-i2c.rules` replaces it.
That rule also gives the displays' I2C buses to the `video` group. Never turn on the `i2c` group line
that upstream keeps commented out: it opens every I2C bus, the memory modules' EEPROMs included.
