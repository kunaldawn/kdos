## About

Drivers for host-based laser printers, among them the HP models that [hplip](#port-hplip) drives only with
HP's closed plug-in.

## Flags

- `MODTIME` — Dates the manual pages from `SOURCE_DATE_EPOCH`, not the build day.
- `-o manual.pdf` — Skips the PDF manual, which differs on every build.

## Notes

- **The source is Debian's cleaned archive of 20171202**, which `openprinting-20261211.patch` brings to
  `version`. Never switch to a later archive, Debian's 20200505 or OpenPrinting's own. Each holds
  `SmartInstallDisable-Tool.run`, HP programs with no licence, and the source archive would pass them on.
  To update, diff this archive against the new release without that file.
- **Do not use `make install`.** It rewrites foomatic's caches and `/etc/hotplug`.
- **HP's firmware is left out, and so is `getweb`, which downloads it.** The udev rule sends
  `/usr/lib/firmware/hp/sihp<model>.dl` to the printer when the owner has put it there.
