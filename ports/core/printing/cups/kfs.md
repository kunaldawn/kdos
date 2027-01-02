## About

CUPS is the print system. It prints to driverless printers, finds them through [avahi](#port-avahi),
and is set up in System Settings. See
[Printing](../../../../docs/kdos/02-user-guide/administration.md#printing).

## Flags

- `-Wl,-z,stack-size=8388608` — musl gives a thread 128 KiB, and `cupsd` adds a driverless printer on one thread.
- `--with-cupsd-file-perm=0755` — the lint refuses upstream's `0700`.
- `--with-cups-user=lp` — filters and backends run as `lp`.
- `--with-system-groups="lpadmin root"` — without the switch configure takes groups from the build machine; without `root`, `sudo lpadmin` is `Forbidden`.
- `--enable-acl` — lets the second group read the root certificate.
- `--with-optim` — the tree's flags without `-std=gnu11`, which is for C only and reaches `g++` too.
- `--with-ondemand=no` — no start on demand: `cupsd` runs all the time.

## Notes

- Without `local-names-through-avahi.patch` no discovered printer can be added. musl's `getaddrinfo()`
  does not resolve `.local` names, and every such printer has one.
- `no-idle-exit.patch` exists because `--with-idle-exit-timeout=no` still writes the directive, and
  `cupsd` logs an error for it at each start.
- `lpadmin` must stay first in the groups: the first one owns the root certificate.
- `BUILDROOT` is the staging directory. `build.sh` then removes `/run` and `/tmp` from it, which the lint
  refuses.
- Repology lists CVE-2008-1033, CVE-2009-0032 and CVE-2022-26691. None is in this source.
