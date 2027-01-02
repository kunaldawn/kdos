## About
plasma-disks warns you when a drive reports that it is failing, and shows each drive's health in Info
Center. It reads the data through `smartctl` from [smartmontools](#port-smartmontools).

## Notes
- **Its root helper finds `smartctl` in `/usr/sbin`**, `/sbin` or `/usr/local/sbin` only.
- **Without [udisks2](#port-udisks2) no drive is listed.** The build does not check for it.
