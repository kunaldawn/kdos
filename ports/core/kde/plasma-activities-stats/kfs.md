## About

Plasma Activities Stats gives the lists of recent and frequent files that Kickoff, the task manager,
KRunner and Dolphin show.

## Notes

It reads the database of [kactivitymanagerd](#port-kactivitymanagerd), which is built in a later phase
and so cannot be in `depends`. Without the daemon every list is empty.
