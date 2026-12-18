## About

execline is skarnet's scripting language with no interpreter loop: a script is one command line,
and each program in it does its one job and then executes the rest of the line. Its library is
what [s6](#port-s6) links. KDOS runs one of its programs at every boot: `06_utmps` starts the
login-record daemon through execline's `cd`, which sets the directory the daemon finds its
`utmp` in (see [Login records](../../../../docs/kdos/03-architecture/boot-and-init.md#login-records)).

## Notes

**`execline-cd` is a link to `cd`.** execline 2.10 installs as `cd` the program earlier releases
installed as `execline-cd`, and installs no `execline-cd`. KDOS 0.2's `06_utmps` runs
`/usr/bin/execline-cd`. A machine with one slot updates in place and keeps the service scripts
it was installed with, and an upgrade of this package removes every file the new package does
not list. Without the link, such a machine's `utmpd` exits 127 every five seconds after the
update and nothing writes `utmp`. `testing/updatecompat.sh` fails a release candidate that drops
a program 0.2's `fs/` runs (see
[Testing](../../../../docs/kdos/05-developer/testing.md#updatecompatsh)).
