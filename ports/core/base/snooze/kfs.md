## About

snooze is a single small program that sleeps until the clock matches the time given in its
options, runs one command, and exits. The [periodic jobs]{.idx} KDOS ships run under no cron
daemon: each is one `snooze`, started by the `ksvc` supervisor, which restarts it after every run
so it sleeps again until the next slot (see
[No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)). A cron daemon,
`crond`, does run, but only for users' own crontabs (`crontab -e`); it reads no `/etc/crontab`,
so no job is in both.

- **System timers.** At boot `/etc/init.d/18_timers.sh` starts one supervised `snooze` per line of
  `/etc/kdos/timers.d/*.timer`; the shipped ones run the update check and `fstrim -a`.
- **Per-user timers.** Each user session's `timers` service runs the lines of
  `/etc/kdos/user-services/timers.d` and `~/.config/kdos/timers.d`, each in a loop of its own
  around `snooze`.
- **Reminders.** `kdos remind` writes each reminder as a file in
  `~/.config/kdos/timers.d`, so it survives a logout, and tells the running timer service to read
  that directory again.

The format of a timer line, and how a missed slot is caught up with `-s` and `-t`, is in
[Periodic jobs](../../../../docs/kdos/02-user-guide/administration.md#periodic-jobs).

## Flags

- `PREFIX=/usr` — The Makefile has no configure step and installs under `/usr/local` by default;
  this puts `snooze` in `/usr/bin` and its manual page in `/usr/share/man/man1`.
- `CFLAGS="$CFLAGS"` — Replaces the Makefile's own `CFLAGS = -g -O2 -Wall -Wextra
  -Wwrite-strings` with the tree's release flags. A variable on the `make` command line overrides
  the Makefile's assignment; the environment alone would not.
