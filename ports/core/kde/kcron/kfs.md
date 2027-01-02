## About

KCron is the Task Scheduler page of System Settings. It edits your own crontab and, with an
administrator's password, `/etc/crontab`.

## Notes

Two ports are in `depends` that nothing links. [cronie](#port-cronie) gives the `crontab` command;
without it the page opens empty and every save fails. "Run now" starts the job in
[konsole](#port-konsole).
