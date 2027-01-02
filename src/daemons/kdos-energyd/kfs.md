## About

`kdos-energyd` works out which applications use the processor's energy, and so which one drains the
battery. `kdos-energy` prints its report, and System Monitor's KDOS pages read `kdos-energy --json`.
What it measures is in [kdos-energyd](../../../docs/kdos/04-programs/daemons.md#kdos-energyd).

## Notes

One binary has two names, and the name decides what it does. `/usr/sbin/kdos-energyd` is the daemon;
the link `/usr/bin/kdos-energy` is the client.

`/etc/init.d/56_energyd.sh` skips the daemon when no energy counter can be read. The daemon's own
test is stricter: it refuses to start when it cannot read the first domain it keeps. On a machine
between the two, the supervisor starts it again every five seconds.

Leave a measuring window out of the ledger when the machine slept in it. The counter runs on from
wherever the firmware left it, and the difference would be charged to whatever ran at the time.
