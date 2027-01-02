## About
sysklogd is `syslogd`, the [system log]{.idx} daemon. It writes the messages of programs and the
kernel to `/var/log`, and `22_syslog.sh` starts it. Which message goes to which file is in
[Logs](../../../../docs/kdos/02-user-guide/administration.md#logs).

## Flags
- `--runstatedir=/run` — Put the cache and the pid file in `/run`.
- `--without-logger` — [util-linux](#port-util-linux) owns `/usr/bin/logger`.

## Notes
In `/etc/syslog.conf`, which the recipe writes:

- Set the rotation of one file with `;rotate=SIZE:COUNT` after its path. A line that starts with the
  path is read as a selector and refused.
- Keep the global `rotate_size`. On the live medium `/var/log` is in RAM, and no `logrotate` job
  exists.
- Keep `notify /usr/libexec/sysklogd/rotated`. `syslogd` makes a rotated file `root:root`; the
  script gives three logs back to `wheel`, so that KSystemLog can read them.
- Keep `secure_mode 2`. Without it `syslogd` opens UDP port 514 and writes any host's messages.
