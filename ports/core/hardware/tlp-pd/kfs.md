## About

tlp-pd serves the D-Bus interface of power-profiles-daemon, so Plasma's power profile switcher runs
`tlp power-saver`, `tlp balanced` or `tlp performance`. It is
[a second build](../../../../docs/kdos/05-developer/writing-ports.md#a-second-build-of-the-same-source)
of [tlp](#port-tlp), because it needs [python3-gobject](#port-python3-gobject) from a later phase.

## Flags

- `TLP_WITH_ELOGIND=1` — This and the paths after it are `tlp`'s own `make` line. They must stay the
  same, because tlp-pd reads the run directory `tlp` writes.
- `TLP_NO_INIT=1` — Installs no init script; `56_tlppd.sh` is KDOS's.

## Notes

`version` must equal `tlp`'s: tlp-pd runs the `tlp` installed beside it.

`build.sh` deletes the D-Bus activation files. Their `Exec=` is `/bin/false`, so a call made before
the daemon is up would fail instead of finding no owner.

The init script must pass `--foreground`. Otherwise tlp-pd forks, `ksvc` takes that for an exit, and
it starts a second copy every five seconds.

`ksvc` sends standard error to the system log. Without `log-stderr-tty.patch` each message is there
twice.
