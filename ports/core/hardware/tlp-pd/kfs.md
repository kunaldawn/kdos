## About

tlp-pd is what makes the power profile switcher on the desktop work. It is the power-profiles
daemon of [TLP](#port-tlp), the laptop power manager. A daemon is a program that runs in the
background and waits for requests.

It is a Python program written on GLib's D-Bus bindings. D-Bus is the message system that programs
use to call each other, and the system bus is the one bus shared by the whole machine. On that bus
tlp-pd owns two names, `org.freedesktop.UPower.PowerProfiles` and `net.hadess.PowerProfiles`, and
serves on them the interface of power-profiles-daemon. PowerDevil and the battery applet's profile
switcher talk to it. Each switch runs `tlp power-saver`, `tlp balanced` or `tlp performance`, so
TLP's own settings stay the tuning under every profile. `tlpctl` is its command-line client.

It is a second build of TLP's source (see
[A second build of the same source](../../../../docs/kdos/05-developer/writing-ports.md#a-second-build-of-the-same-source)).
The recipe uses the same tarball under `tlp`'s file name and checksum and the same `make`
variables, and runs only the `install-pd` and `install-man-pd` targets. It is a port of its own
because it needs [python3-gobject](#port-python3-gobject), which is built in a later phase than
`tlp`. Both recipes carry `group = tlp`. The `version` here must equal `tlp`'s, because tlp-pd
runs the `tlp` installed beside it.

## Flags

- `TLP_WITH_ELOGIND=1` — With `TLP_WITH_SYSTEMD=0`, `TLP_ELOD=/usr/lib/elogind/system-sleep`,
  `TLP_SBIN=/usr/sbin`, `TLP_BIN=/usr/bin`, `TLP_TLIB=/usr/share/tlp`, `TLP_ULIB=/usr/lib/udev`,
  `TLP_CONFDIR=/etc/tlp.d` and `TLP_CONFDEF=/usr/share/tlp/defaults.conf`: this is `tlp`'s own
  `make` line. It is repeated here so that `tlp-pd` and `tlpctl` are generated with the paths
  `tlp`'s own scripts use. `install-pd` puts `tlp-pd` in `TLP_SBIN` and `tlpctl` in `TLP_BIN`. `tlp-pd` runs `tlp`
  from `PATH`, and reads the last profile `tlp` applied from its run directory, which is the one
  path generated into it.
- `TLP_NO_INIT=1` — Install no SysV `/etc/init.d/tlp-pd`, the boot script that `install-pd`
  otherwise installs with its defaults file. KDOS's own `56_tlppd.sh` starts the daemon.

## Notes

With `TLP_WITH_SYSTEMD=0`, `install-pd` installs no `tlp-pd.service`, the systemd unit. It still
installs D-Bus activation files for both bus names. An activation file tells the bus which program
to start when someone calls a name that nobody owns yet. In these two the `Exec=` is `/bin/false`
and the `SystemdService=` names that unit. `build.sh` removes `/usr/share/dbus-1/system-services`,
because an activation file that runs `/bin/false` would turn a call made before the daemon is up
into a failed activation.

tlp-pd is started at boot instead, by `56_tlppd.sh` under `ksvc`, the KDOS program that supervises
daemons. That happens after `55_tlp.sh` has applied the boot profile, which tlp-pd reads back.
Outside systemd tlp-pd forks into the background unless it is given `--foreground`, and the
script passes it: a daemon that forks leaves `ksvc` watching a process that exits 0 at once, and
`ksvc` then starts a second copy every five seconds, which finds the bus name taken and exits.

Run in the foreground outside systemd, tlp-pd also copies every log message to standard error
beside the system log, and `ksvc` forwards a supervised daemon's standard error to the system log
as well, which would put each line in `/var/log/messages` twice, the second as
`tlp-pd: tlp-pd: …`. `log-stderr-tty.patch` makes that copy only when standard error is a
terminal, as it is for a person running `tlp-pd --foreground` by hand. A Python traceback still
goes to standard error, and from there to the log.

`install-man-pd` still installs the manual page `tlp-pd.service(8)`, which documents the unit, and
`build.sh` removes it. `tlp-pd(8)` and `tlpctl(1)` ship.

The D-Bus policies under `/usr/share/dbus-1/system.d` let only root own the two names and let any
client call them. Changing the profile is a separate permission: it is the polkit action in
`tlp-pd.policy`, and polkit is the service that decides who may carry out an administrative
action.
