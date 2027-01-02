## About
The driver that lets [pcsc-lite](#port-pcsc-lite) talk to USB smart card readers, which includes
the smart card side of security keys such as YubiKeys.

## Flags
- `-Dserial=true` — Also build `libccidtwin`, the driver for serial readers.
- `-Denable-extras=false` — Build no examples or contrib programs, `Kobil_mIDentity_switch` among
  them.
- `-Dudev-rules=false` — meson would install the rule in `/lib/udev`, which eudev's `udev.pc`
  names, so `build.sh` installs it in `/usr/lib/udev/rules.d`.

## Patches
- `no-kobil-switch.patch` — Removes the udev rule that runs `Kobil_mIDentity_switch`, which this build does not install.

## Notes
The rule gives each reader to the group `pcscd`, which [pcsc-lite](#port-pcsc-lite)'s
`postinstall.sh` creates. The service `47_pcscd` runs as root and opens a reader either way; a
`pcscd` under its own account needs the rule.
