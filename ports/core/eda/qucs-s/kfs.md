## About

Qucs-S draws a circuit, simulates it and plots the result. [ngspice](#port-ngspice) or its own RF
simulator `qucsator_rf` does the simulation. Filter and line calculators and the S-parameter viewer
`qucs-sspar-viewer` come with it.

## Patches

- `gperfapphash-no-dos2unix.patch` — Drops a needless `dos2unix` run; the tool is not a port and the build stops on it.

## Notes

- **Use the release archive, not the tag's.** The tag lacks the submodules, and configure then
  leaves out the RF simulator and the viewer with only a message. The `test -x` lines stop such a
  build.
- ADMS is not a port. With `-DWITH_ADMS=ON` configure stops.
- The viewer's `StartupWMClass` is its program name, `qucs-sspar-viewer`, which Qt uses as the app
  id.
