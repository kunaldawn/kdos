## About

The programs that show processes and memory: `ps`, `top`, `free`, `pgrep`, `pkill`, `uptime`, `w`, `watch`
and `sysctl`.

## Flags

- `--disable-kill` — [util-linux](#port-util-linux) has `kill`.
- `CPPFLAGS=-I/usr/include/utmps` — With `LIBS="-lutmps -lskarnet"`, read login records through
  [utmps](#port-utmps); musl's functions report nobody.
- `-Wl,--no-as-needed` — Keep utmps linked into every program. The tree's `--as-needed` would drop it where
  the linker sees no use, and `uptime` then counts no users.
