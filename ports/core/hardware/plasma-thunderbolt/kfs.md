## About

plasma-thunderbolt lets you manage Thunderbolt devices from the Plasma desktop. Thunderbolt is a
high-speed connection for docks, external disks and displays. The work underneath is done by
[bolt](#port-bolt), the Thunderbolt device manager, and this port is Plasma's front end to it. It
installs two parts:

- the Thunderbolt page of System Settings (`kcm_bolt`), which authorises, trusts and forgets
  devices;
- a module of the KDE daemon (`kded_bolt`) that raises a notification when an unauthorised device
  is plugged in and offers to authorise it.

Both talk to bolt's daemon, `boltd`, through the port's own library, `libkbolt`. The conversation
goes over D-Bus, the message system that programs use to call each other. `boltd` answers to the
name `org.freedesktop.bolt` on the system bus, the bus that serves the whole machine.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

[bolt](#port-bolt) and [kded](#port-kded) are in `depends` because the port needs them at run
time. The system bus starts `boltd` on the first call made to it, through the
`Exec=/usr/libexec/boltd` line of its service file. Two things make that call: bolt's boot script,
at start-up on a machine with a Thunderbolt controller, and bolt's udev rule, when a controller
appears later. udev is the service that reacts to hardware appearing.

Enrolling, authorising and managing a device always asks for an administrator's password, even
for a member of the `wheel` group sitting at the machine. polkit is the service that decides who
may carry out an administrative action. KDOS's `/etc/polkit-1/rules.d/50-kdos.rules` answers the
three bolt actions before bolt's own rule, which would grant them to `wheel` without a password
(see
[What `50-kdos.rules` changes](../../../../docs/kdos/03-architecture/security-model.md#what-50-kdosrules-changes)).

The kded module is a plugin that `kded6` loads at login. Without it nothing announces a new
device.

`FindBolt.cmake` looks for `boltd` under `/usr/lib/bolt` and on the program search path, not in
`/usr/libexec`. The configure step therefore reports bolt as missing even when it is installed. The
check is a run-time note only and changes nothing in the build.
