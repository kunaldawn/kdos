## About

plasma-disks watches the health of the machine's drives and tells you when one reports trouble.
Drives keep their own health record, called SMART. A kded module (a small part of the KDE session
daemon) asks Solid, KDE's hardware library, for every disk. It reads each one's SMART status
through `smartctl` from [smartmontools](#port-smartmontools). When a drive reports itself failing
or past an alarming threshold, the module raises a notification. The SMART Status page of Info
Center shows the full report.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Reading SMART data needs root, and the module runs as the person logged in. So the module calls
`kded-smart-helper`, a KAuth helper: a small program that does one task as root on the module's
behalf. The helper runs `smartctl --all --json=c` with `PATH` set to
`/usr/sbin:/sbin:/usr/local/sbin`. smartmontools installs `smartctl` in `/usr/sbin`, which is the
first entry. A copy anywhere else is not found.

polkit, the service that decides who may do an administrative task, knows the helper's permission
as the action `org.kde.kded.smart.smartctl`. Upstream's own policy grants it to active and inactive
local sessions. The module checks at login, once a day and for each drive plugged in, and those
checks ask for no password in a session elogind tracks (see
[The security model](../../../../docs/kdos/03-architecture/security-model.md)).

The configure looks for `smartctl` only to report it. Disks are enumerated through Solid's UDisks2
backend, so [udisks2](#port-udisks2) is in `depends` for run time. Without it no drive is listed.
