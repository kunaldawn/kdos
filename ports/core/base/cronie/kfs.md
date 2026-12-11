## About

cron is the traditional Unix way to run a command on a schedule, such as every night at two. Each
user lists their scheduled jobs in a file called a crontab. cronie is the cron of Fedora and RHEL,
and it installs three programs:

- `crond`, the daemon (a program that runs in the background) that runs each user's scheduled
  jobs;
- `crontab`, the program a user installs, lists and removes their crontab with;
- `cronnext`, which prints when a job runs next.

On KDOS it is the scheduler for the crontabs people write, and only for those. System Settings'
Task Scheduler page (kcron) edits a user's jobs through `crontab`.

The system's own schedules are not cron jobs. They stay `snooze` timers in `/etc/kdos/timers.d`,
run by `18_timers.sh`. A user's timers in `~/.config/kdos/timers.d` are run by their
[user services](../../../../docs/kdos/06-reference/glossary.md#user-service).

`crond` is started at boot from an init script under
[`ksvc`](../../../../docs/kdos/06-reference/glossary.md#ksvc), the KDOS service supervisor. See
[No systemd init, units or service manager](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager).

## Flags

- `--localstatedir=/var` — Keep the crontabs in `/var/spool/cron/<user>`. The directory that holds
  them is called the spool. Left at its default, the spool would be `/usr/var/spool/cron`.
- `--runstatedir=/run` — Write `crond.pid`, the file that records the daemon's process id, in
  `/run`. The default is `<localstatedir>/run`.
- `--disable-anacron` — Build no `anacron`, which catches up daily, weekly and monthly jobs a
  powered-off machine missed. Those are system schedules, and on KDOS system schedules belong to
  `snooze`. The flag also leaves out the copy of glibc's `obstack` that anacron needs on
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS uses.
- `--disable-syscrontab` — `crond` does not read `/etc/crontab`. A system job belongs in
  `/etc/kdos/timers.d`, where `snooze` runs it. With two places for system schedules, a job could
  be written to the one nobody reads. One consequence: kcron's system-crontab page edits
  `/etc/crontab`, so its entries do not run. `/etc/cron.d` is read whatever this flag says, and no
  port installs anything there.
- `--with-inotify` — `crond` watches the spool and `/etc/cron.d` with inotify, the kernel's way of
  telling a program that a file has changed. It reloads a crontab as soon as it changes, instead
  of checking modification times once a minute.
- `--without-pam` — Run jobs without opening a PAM session. PAM is the library programs use to
  check who may log in and to set up a login. With PAM, `crond` and `crontab` need their own
  service file, because `/etc/pam.d/other` denies everything. Without PAM, a job registers no
  session with [elogind](../../../../docs/kdos/06-reference/glossary.md#elogind), and a job does
  not need one.
- `--without-selinux`, `--without-audit` — No SELinux contexts and no Linux audit records. Neither
  library is a port.
- `--with-editor=/usr/bin/nano` — The editor `crontab -e` runs when neither `VISUAL` nor `EDITOR`
  is set. Left at its default, configure looks for `vi` on the build machine and compiles in
  `/usr/bin/vi`, which the image does not have. [nano](#port-nano) is in `depends` for this.

## Notes

**`crontab` is setuid root.** A setuid root program runs with root's rights whoever starts it.
`crontab` needs that for two things an ordinary user cannot do: it writes
`/var/spool/cron/<user>`, and it touches the spool directory, which is mode 0700 and owned by
root. For everything else (running the editor, reading the new file) it drops back to the
caller's identity.

`make install` installs it 0755, so the recipe sets mode 4755 itself. It is setuid, not setgid to
a `crontab` group as some distributions build it, because KDOS ships no setgid binary; see
[setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries).

The spool directory is not in the package, because `kpkgadd` would create it 0755. The init
script, `/etc/init.d/85_crond.sh`, creates it 0700 when it is missing. It does so before it starts
`crond`, which refuses to start without it.

**`/etc/cron.deny` ships empty.** `crontab` refuses every user but root unless `/etc/cron.allow`
or `/etc/cron.deny` exists. An empty deny list lets every account keep a crontab. The recipe also
creates the empty `/etc/cron.d`. `crond` reads that directory at every reload, and logs a failure
when it is missing.

**Job output.** Without `-s`, `crond` mails a job's output through `/usr/sbin/sendmail`. On KDOS
that program is msmtp, which has nowhere to deliver a local message. The init script therefore
runs `crond -n -s -m off -P`:

- `-n` keeps it in the foreground, for `ksvc` to supervise.
- `-s` sends a job's output to syslog, the system log, under cron's own facility.
- `-m off` stops `crond` trying to mail anything at all.
- `-P` lets a job inherit the daemon's `PATH`, which the boot scripts extend with `/usr/local`, so
  a job that names `kdos` by its bare name finds it.

Alpine carries one patch, completing the `error_func` prototype of `load_entry()` for GCC 15's
default C23. The tree compiles C with `-std=gnu11`, under which the original declaration is valid,
so the patch is not carried.
