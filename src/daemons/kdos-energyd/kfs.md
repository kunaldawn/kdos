## About

`kdos-energyd` works out which applications are using the processor's energy. It is a daemon, a
program that runs in the background, and it is what you ask when you want to know which program
is draining the battery.

It samples the kernel's [RAPL](../../../docs/kdos/06-reference/glossary.md#rapl) energy counters
under `/sys/class/powercap`, which only root may read. It then divides the energy among the
running programs. A boxed application is named by the container its processes run in. Every boxed
application is its own rootless container under a known name, so the attribution starts from an
identity rather than a guess. The daemon reports relative shares, never watt-hours.

Two things read its figures:

- `kdos-energy` prints its report.
- System Monitor's KDOS energy and box pages read `kdos-energy --json`, whose rows carry the app
  and its box as separate fields beside the display name.

What it measures and how it splits the figure is in
[kdos-energyd](../../../docs/kdos/04-programs/daemons.md#kdos-energyd).

The port is KDOS's own C, with no upstream source. `build.sh` compiles the daemon's own files with
the sources of `libkbase` and `libkproc` and nothing else. To find the box a process belongs to,
the daemon walks the process's parent chain itself. `libkproc` recognises `conmon`, podman's
per-container supervisor, which is where the walk stops, and reads the box's name from its command
line. See
[How the libraries are built](../../../docs/kdos/05-developer/c-libraries.md#how-the-libraries-are-built) and
[libkproc](../../../docs/kdos/05-developer/c-libraries.md#libkproc).

## Notes

One binary has two names. `/usr/sbin/kdos-energyd` is the daemon and serves
`/run/kdos-energyd.sock`. `/usr/bin/kdos-energy` is a link to it and runs it as the client. The
name it was started under is the whole switch.

The boot script and the daemon test for the counters differently. `/etc/init.d/56_energyd.sh`
skips the daemon at boot when no `energy_uj` counter is readable at all. The daemon's own test is
narrower: it refuses to start when the first domain it keeps (the platform's `psys` domain, where
there is one) cannot be read. A machine with one readable counter but an unreadable first domain
passes the script's check, and the supervisor then restarts the refusing daemon every five
seconds; see
[Supervision and logging](../../../docs/kdos/04-programs/daemons.md#supervision-and-logging).

The daemon measures in ten-second windows. A window during which the machine was suspended is
left out of the ledger and counted in the report instead. To spot one, the daemon compares
`CLOCK_BOOTTIME` with `CLOCK_MONOTONIC` across each window. It does this because the RAPL counter
after a resume runs on from wherever the firmware left it, and the difference across the suspend
would otherwise be charged to whatever was running when the lid closed and opened.
