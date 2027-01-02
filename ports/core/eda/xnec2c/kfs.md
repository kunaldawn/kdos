## About

xnec2c models antennas with the NEC2 method, and draws currents, radiation patterns, impedance, gain
and SWR in a GTK 3 window.

## Notes

- The archive has no `configure`, so `autoreconf -fi` runs first. It needs `autopoint` from
  [gettext](#port-gettext).
- Keep `-g0`: the program's own flags contain `-g`.
- [openblas](#port-openblas) is loaded when the user chooses it in the program. The build does not
  notice when it is missing.
- `build.sh` replaces upstream's desktop entry, which has no `StartupWMClass`.
