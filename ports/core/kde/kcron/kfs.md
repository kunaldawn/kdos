## About

KCron is the Task Scheduler page of System Settings. You use it to run a command at set times
without writing the schedule by hand. The schedule is a crontab, a text table that lists commands
and when to run them.

The page lists, adds, edits and removes the jobs and environment variables of your own crontab.
With an administrator's password it does the same for the system table, `/etc/crontab`.

KCron is a KCM, a plugin that System Settings or `kcmshell6 kcm_cron` opens, so it has no window
of its own. On KDOS it edits what [cronie](#port-cronie) runs. Cron serves the jobs people
write, and snooze keeps running the timers the system ships in `/etc/kdos/timers.d`.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes [kdoctools](#port-kdoctools), the tool
  that builds the handbook, a requirement. Upstream looks for it as optional. With the flag, a
  missing kdoctools stops the configure instead of leaving the handbook out.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The page reads your table with `crontab -l` and writes it by piping the new table to `crontab`.
The `crontab` program from cronie is therefore what the page needs at run time. Without it the
page opens empty and every save fails.

The page reads the system table from `/etc/crontab` directly, and shows it only when that file
exists.

Saving the system table goes through a KAuth helper, `kcron_helper`, which runs as root. KAuth
is the KDE framework that lets a desktop program hand one privileged task to a small helper
program. The helper is reached through polkit, the service that decides whether a user
may perform a privileged action. The action is `local.kcron.crontab.save`, and its rule is
`auth_admin` with the answer kept for the session. The port installs the helper with its D-Bus
system service, its bus policy and its polkit action. The authentication dialog comes from the
session's polkit agent.

"Run now" starts the job's command in [konsole](#port-konsole), which it starts by name. That is
why Konsole is in `depends` for run time.

The build compiles one test program, `taskvalidatortest`, even though the recipe turns tests
off. Upstream's `CMakeLists.txt` adds its `autotests` directory whatever `BUILD_TESTING` says.
Nothing from that directory is installed.
