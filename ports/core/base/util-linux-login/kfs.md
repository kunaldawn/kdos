## About
This port is `login` alone, which checks the password on a text console and starts the shell. It is
a second build of the [util-linux](#port-util-linux) tarball, made in `41_system` because `login`
needs [pam](#port-pam).

## Flags
- `--disable-all-programs`, `--enable-login` — Build `login` and nothing else. The rest belongs to
  util-linux.
- `--enable-login-lastlog` — Record each login in `/var/log/lastlog`, which shadow's `lastlog`
  reads.
- `--without-audit` — libaudit is not a port.
- `CPPFLAGS=-I/usr/include/utmps` — Write real login records, with `LIBS` on the `make` line.

## Notes
Keep `version` and `sha256` equal to util-linux's. `group = util-linux` in both makes the version
checker offer one bump; see
[A second build of the same source](../../../../docs/kdos/05-developer/writing-ports.md#a-second-build-of-the-same-source).

`/etc/pam.d/login` must be there. Without it, PAM uses `/etc/pam.d/other`, which refuses everybody,
and the recovery console on tty2 would take no password.

`login -h` uses a PAM service named `remote`. KDOS ships no such file, so that login is refused.

`login` sets `MAIL` to `/var/mail/<user>`, a directory that does not exist.
