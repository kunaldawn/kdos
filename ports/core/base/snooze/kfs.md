## About

snooze is a single small program. It sleeps until the clock matches the time given in its options,
runs one command, and exits.

KDOS uses it for the [periodic jobs]{.idx} it ships, which run under no cron daemon (cron is the
usual background program that runs commands on a schedule). Each job is one `snooze`, started by
the `ksvc` supervisor. The supervisor restarts it after every run, so it sleeps again until the
next slot (see
[No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).

A cron daemon, `crond`, does run, but only for users' own crontabs (`crontab -e`). It reads no
`/etc/crontab`, so no job is in both.

Three things are built on `snooze`:

- **System timers.** At boot `/etc/init.d/18_timers.sh` starts one supervised `snooze` per line of
  `/etc/kdos/timers.d/*.timer`. The shipped ones run the update check and `fstrim -a`.
- **Per-user timers.** Each user session's `timers` service runs the lines of
  `/etc/kdos/user-services/timers.d` and `~/.config/kdos/timers.d`, each in a loop of its own
  around `snooze`.
- **Reminders.** `kdos remind` writes each reminder as a file in `~/.config/kdos/timers.d`, so it
  survives a logout. It then tells the running timer service to read that directory again.

The format of a timer line, and how a missed slot is caught up with `-s` and `-t`, is in
[Periodic jobs](../../../../docs/kdos/02-user-guide/administration.md#periodic-jobs).

## Flags

- `PREFIX=/usr` — Sets where the files are installed. The Makefile has no configure step and
  installs under `/usr/local` by default; this puts `snooze` in `/usr/bin` and its manual page in
  `/usr/share/man/man1`.
- `CFLAGS="$CFLAGS"` — Replaces the Makefile's own compiler options, `CFLAGS = -g -O2 -Wall -Wextra
  -Wwrite-strings`, with the tree's release flags. It has to be on the `make` command line: a
  variable given there overrides the Makefile's assignment, and the environment alone would not.
