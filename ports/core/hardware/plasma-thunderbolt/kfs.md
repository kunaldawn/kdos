## About

plasma-thunderbolt is Plasma's front end to [bolt](#port-bolt), the Thunderbolt device manager: the
Thunderbolt page of System Settings (`kcm_bolt`), which authorises, trusts and forgets devices,
and a module of the KDE daemon (`kded_bolt`) that raises a notification when an unauthorised
device is plugged in and offers to authorise it. Both talk to `boltd` over
`org.freedesktop.bolt` on the system bus through the port's own `libkbolt`.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

[bolt](#port-bolt) and [kded](#port-kded) are in `depends` for run time. `boltd` is started by the
system bus on the first call, through the `Exec=/usr/libexec/boltd` line of its service file;
bolt's boot script makes that call at start-up on a machine with a Thunderbolt controller, and
bolt's udev rule makes it when a controller appears later.

Enrolling, authorising and managing a device always asks for an administrator's password, even
for a member of `wheel` at the machine: KDOS's `/etc/polkit-1/rules.d/50-kdos.rules` answers the
three bolt actions before bolt's own rule, which would grant them to `wheel` without one (see
[What `50-kdos.rules` changes](../../../../docs/kdos/03-architecture/security-model.md#what-50-kdosrules-changes)).
The kded module is a plugin that `kded6` loads at login; without it nothing announces a new
device.

`FindBolt.cmake` looks for `boltd` under `/usr/lib/bolt` and on the program search path, not in
`/usr/libexec`, so the configure reports bolt as missing even with it installed. The check is a
run-time note only and changes nothing in the build.
