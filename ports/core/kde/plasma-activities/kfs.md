## About

Plasma Activities is the client library for activities, Plasma's separate sets of windows and files.
The shell, KWin, Gwenview and kio-extras link it.

## Notes

Without the daemon [kactivitymanagerd](#port-kactivitymanagerd) every call returns nothing, and a
program runs as if activities were off. The daemon cannot be in `depends`, because it is built in a
later phase. `kde-plasma` installs it.
