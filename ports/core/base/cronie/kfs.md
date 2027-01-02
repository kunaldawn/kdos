## About
cronie runs the crontabs people write. The system's own jobs are `snooze` timers.

## Flags
- `--disable-anacron`, `--disable-syscrontab` — System jobs belong in `/etc/kdos/timers.d`, so
  `/etc/crontab` is not read.
- `--with-inotify` — Reload a crontab when it changes.
- `--without-pam` — Needs no `/etc/pam.d` file.
- `--with-editor=/usr/bin/nano` — The default is `vi`, which KDOS lacks.

## Notes
`crontab` must be setuid root, and the install leaves it 0755.

`crontab` refuses every user but root unless `/etc/cron.deny` exists.

The spool is not packaged: kpkg would make it 0755. `85_crond.sh` creates it 0700.
