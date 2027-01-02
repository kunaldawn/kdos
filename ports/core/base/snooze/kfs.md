## About
snooze sleeps until a set time, runs one command and exits. KDOS runs its [periodic jobs]{.idx} with
it: the system timers, each user's timers and `kdos remind`. See
[Periodic jobs](../../../../docs/kdos/02-user-guide/administration.md#periodic-jobs).

## Flags
- `CFLAGS="$CFLAGS"` — Replace the Makefile's own flags, which carry `-g`. Only the command line
  overrides them; the environment does not.
