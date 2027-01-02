## About

cups-browsed turns each printer that [avahi](#port-avahi) finds on the network into a CUPS queue.

## Flags

- `-Wl,-z,stack-size=8388608` — musl gives a thread 128 KiB; the one that creates a queue needs more, and the daemon would crash at the first printer.
- `--with-cups-domainsocket=/run/cups/cups.sock` — where the [cups](#port-cups) port listens.
- `--with-rcdir=no` — the init script is KDOS's own.

## Notes

It runs only while `cupsd` does: `80_cups.sh` starts and stops it. On its own, the script prints
`[SKIP] cups-browsed: CUPS is off`.
