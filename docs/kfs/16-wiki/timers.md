# Timers

A timer runs a command on a schedule. On KDOS it is one line in a `.timer` file, and
[`snooze`]{.idx} sleeps until the time it names. There are three tables:

| Directory | Runs as | When |
|---|---|---|
| [`/etc/kdos/timers.d/`]{.idx term="/etc/kdos/timers.d"} | root | From boot, logged in or not |
| `/etc/kdos/user-services/timers.d/` | Every user | From that user's first login to the last logout |
| `~/.config/kdos/timers.d/` | You | The same |

You can use a crontab too, with `crontab -e` or System Settings' Task Scheduler.
[cronie]{.idx} runs those, and reads no `/etc/crontab`. Unlike a timer, it cannot catch up after the
machine slept.

## Installation

[snooze](#port-snooze) and [cronie](#port-cronie) are on every image, run by the services `timers` and
`crond`. The Task Scheduler page is a port to install: `sudo kdos update install kcron`.

The live medium forgets a job you add, without [persistence](live-persistence.md).

## Configuration

### The line

```text
NAME  TIMESPEC...  --  COMMAND...
```

- `NAME` is letters, digits, `_` and `-`.
- `TIMESPEC` is `snooze`'s own options: `-H 6 -M 30` is half past six, `-d /2` every second day, and
  `-H * -M /10` every ten minutes. See `man snooze`. Times are local.
- `COMMAND` is a list of words, and no shell reads it. There are no quotes, pipes or redirections, and
  `~` and `$HOME` are not expanded. Write paths in full, and put anything longer in a script.

`-s 8h` lets a job run up to eight hours late, once, when the machine wakes from sleep. A time that
passed while the machine was **off** is missed, unless you add `-t FILE` too: `snooze` then counts from
that file's date. The job must touch the file at every run, so make it a script. If nothing does, the job
runs again and again until the slack has passed.

### The jobs KDOS ships

| Job | When | Runs |
|---|---|---|
| `update-check` | 04:17 | `kdos update check`, which downloads nothing |
| `fstrim` | 12:47 | `fstrim -a` |
| `box-gc`, for every user | Every ten minutes | `kdos-box gc`, which stops idle boxes |
| `updatedb`, in your table | 03:05 | `kdos-updatedb`, the index for `locate` |
| `backup`, in your table | 03:40, commented out | `kdos backup run` |

## Usage

### Seeing what is scheduled

```bash
service status timers                # the system's jobs
ksvc check kdos-timer-update-check   # one of them
service --user status timers         # your own
snooze -n -H 4 -M 17                 # the next five times these options match
```

A system job is `[FAIL]` for the five seconds after a run that failed. `service status timers` exits 0
only when every job is `[ OK ]`.

### Adding a system job

1. Check the times with `snooze -n`.
2. Write the line as root into a file ending `.timer` in `/etc/kdos/timers.d/`:

   ```text
   mybackup  -H 6 -M 30 -s 2h  --  /usr/local/sbin/mybackup --quiet
   ```

3. Read the table again. This also stops a job that is running:

   ```bash
   sudo service restart timers
   ksvc check kdos-timer-mybackup
   ```

### Removing or changing a system job

Stop the job before you touch its line. `service stop timers` stops only the jobs still in the table.

```bash
sudo ksvc stop-supervised kdos-timer-mybackup
```

Then delete or edit the line, and run `sudo service restart timers`.

To run a job now, type its command. `sudo service disable timers` keeps every system job from starting
at boot.

### Adding a job of your own

Write the line into a file ending `.timer` in `~/.config/kdos/timers.d/`, check its times with
`snooze -n`, and read the tables again:

```bash
service --user restart timers
```

This stops any that is running. `loginctl enable-linger` keeps your jobs going with no login.

For a one-off reminder, use `kdos remind in 20m tea`.

## Tips

- **Give each job its own minute.** A laptop that wakes runs every late job at once.

## Troubleshooting

**A system job never fires.** Read what the service said at boot:

```bash
cat /run/kdos-init.timers.log
```

| Message | Cause |
|---|---|
| `bad timer name` | The name may hold only letters, digits, `_` and `-` |
| `no '--' or no command` | The line is incomplete |
| `[SKIP] … which is not on this image` | The command is not installed. The job stays `[DOWN]` |

Correct the line and restart `timers`. Any message left then appears on the terminal.

**A system job ran and did nothing useful.** Read its output:

```bash
sudo cat /run/kdos-svc.kdos-timer-NAME.log
sudo grep kdos-timer-NAME /var/log/messages
```

**A job of yours never fires.** A line with a mistake is skipped. The reason is in
`$XDG_RUNTIME_DIR/ksvc/kdos-svc.timers.log`, and so are your jobs' errors. Their standard output is
thrown away. The file name must end in `.timer`.

**A job missed its time while the machine was off.** Add `-t FILE` beside `-s`.

## Known gaps

- No timer installs updates.

## See also

- [Periodic jobs](../../kdos/02-user-guide/administration.md#periodic-jobs): the short guide
- [/etc/kdos/timers.d/ and ~/.config/kdos/timers.d/](../../kdos/06-reference/configuration.md#etckdostimersd-and-configkdostimersd): the format's reference
- [kdos remind](../../kdos/04-programs/kdos-command.md#kdos-remind): reminders
- [Backups](backups.md), [Services](services.md), [Logs](logs.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 393.* Previous: [392. Writing a service](writing-a-service.md) · [Contents](../README.md) · Next: [394. Logs](logs.md)
