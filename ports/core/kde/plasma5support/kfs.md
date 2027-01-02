## About

Plasma 5 Support keeps Plasma 5's data engines for the widgets that still read them, in
[plasma-workspace](#port-plasma-workspace), [plasma-desktop](#port-plasma-desktop) and
[kdeplasma-addons](#port-kdeplasma-addons).

## Notes

[gpsd](#port-gpsd) is in `depends` because the GPS provider is built whenever its library is found, and
there is no switch. [lsof](#port-lsof) is there for run time: without it the message that a device is
busy names no program.
