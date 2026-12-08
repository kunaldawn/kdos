## About
[hyperfine]{.idx} benchmarks commands, which means it measures how long they take to run. It runs
each command many times, after optional warm-up runs, and reports the mean, the spread and the
minimum and maximum. It warns about statistical outliers, and it compares several commands
against each other.

It is the general form of the discipline
[`kdos march`](../../../../docs/kdos/04-programs/kdos-command.md#kdos-march)
applies to one question, whether a processor tuning flag is worth keeping. That discipline is
several runs, the machine's own noise measured, and no difference reported that does not clear
it.

## Notes
The manual page is shipped rendered in the source, as `doc/hyperfine.1`, and installed as it is.
