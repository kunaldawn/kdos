## About

KSystemLog shows the system's log files, one kind to a tab. `/usr/share/kdos/xdg/ksystemlogrc`
points it at the files of [sysklogd](#port-sysklogd); upstream's paths are Debian's.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Stop when [kdoctools](#port-kdoctools) is
  missing, or the handbook is left out.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Journald=ON` — KDOS has no systemd journal.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Audit=ON` — libaudit is not a port.

## Notes

- **Keep `no-substitute-uid.patch`.** Without it the menu starts the program as root through
  `kdesu`, and it finds no display and aborts.
- **Who can read what.** `/var/log/messages` and `auth.log` are for `wheel`. The kernel tab runs
  `dmesg`, which only root may, so it stays empty; the same lines are in the system tab.
