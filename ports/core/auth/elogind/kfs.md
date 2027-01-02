## About

elogind is systemd's logind as a daemon of its own, and the one logind on KDOS. SDDM, KWin,
PowerDevil, the lock screen and [polkit](#port-polkit) use it for sessions, devices and suspend.

## Flags

- `--libexecdir=/usr/lib/elogind` — The value is the directory itself; with `/usr/lib` the daemon
  would collide with `/usr/lib/elogind`.
- `-Dmode=release` — With no value, meson takes the first choice, `developer`.
- `-Dcgroup-controller=elogind` — Left empty, it is the init of the build machine.
- `-Dhalt-path=/sbin/halt` — This and the other `-path` options would be probed on the build
  machine.
- `-Dutmp=false` — SDDM and `login` write the records through [utmps](#port-utmps); musl's functions
  do nothing.

## Notes

- **Stay on 255** (`series`). Alpine's musl patches cover it only, and 257 does not build with them.
  `0005` and `0007` are left out because they fail against 255.27.
- **`/run/user/<uid>` belongs to [turnstile](#port-turnstile).** Without `no-runtime-dir.patch`, a
  logout deletes the sockets of every box. Without turnstile in the PAM stack, KWin does not start.
- **D-Bus activation file.** `build.sh` deletes it, or the bus could start a second elogind.
- **Configuration is in `fs/`.** A copy in the package would be installed over it.
- **Seats.** Without `71-seat.rules`, seat0 has no graphics device and the login screen does not
  start.
- **polkit is no dependency.** `-Dpolkit=enabled` needs it at run time only; adding it makes a
  cycle.
- **coreutils** is in `depends` because setup runs `realpath --relative-to`, which toybox lacks.
