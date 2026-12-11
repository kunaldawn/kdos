## About
utmps keeps the login records of the system: who is logged in at the moment, and the history
of logins, logouts, boots and shutdowns. Commands such as `who` and `last` read these records.
Programs reach them through a standard set of C functions called the `utmpx` interface, and utmps
is skarnet's implementation of that interface.

The `utmp` and `utmpx` functions of musl, the KDOS C library, are stubs that store nothing, so on
KDOS these records exist only because of this package.

The package installs:

- `libutmps`, a library that sends each call over a socket, a special file through which two
  programs on the same machine talk to each other.
- `utmps-utmpd` and `utmps-wtmpd`, the two daemons (background programs) that answer those calls.

`/etc/init.d/06_utmps.sh` starts both daemons under the supervisor, `ksvc`, which watches a
daemon and starts it again if it stops. What each daemon keeps, and who may write to it, is in
[Login records](../../../../docs/kdos/03-architecture/boot-and-init.md#login-records)
and [utmpd and wtmpd](../../../../docs/kdos/04-programs/daemons.md#utmpd-and-wtmpd).

Every program that reads or writes the records must link `libutmps`, because utmps lays out a
record differently from musl. For that reason
[sysvinit](#port-sysvinit), [util-linux](#port-util-linux), [shadow](#port-shadow),
[coreutils](#port-coreutils) and [procps-ng](#port-procps-ng) are all built against it.

utmps itself is built on [skalibs](#port-skalibs). The daemons run behind `s6-ipcserver` from
[s6](#port-s6), which is needed only when they run.

## Flags
- `--enable-shared` — Build `libutmps.so`, the shared library that programs load when they start,
  as well as `libutmps.a`, the static one that is copied into a program when it is linked.
  skarnet's configure builds static libraries only unless this is given.
- `--disable-allstatic` — Link the programs against shared libraries, skalibs' `libskarnet.so`
  among them. skarnet's default is to prefer the static archives.
- `--enable-pkgconfig` — Write and install `libutmps.pc`, the file that tells `pkg-config` how
  to compile and link against the library.
- `--with-pkgconfig` — Find skalibs through `pkg-config` while configuring, and stop if it is
  missing or too old.
- `--enable-utmp` — Also install a `utmp.h` with the Linux-specific `utmp` declarations, beside
  `utmpx.h`. Programs that include the older header need it.
- `--disable-rpath` — Link `libutmps.so` with no run-time library path, a list of directories
  stored in a library for the dynamic loader, the program that finds shared libraries when a
  program starts. Left on, it would carry `-rpath=/usr/lib`, a directory the dynamic loader
  searches anyway.

## Notes
The headers go to `/usr/include/utmps/`. They do not replace musl's `<utmpx.h>` and `<utmp.h>`,
because the switch that would overwrite musl's, `--enable-libc-includes`, is not passed.

A program that uses the records therefore has to do two things: put that directory ahead of the
C library's headers, and link the library by name. This is why the recipes of its consumers pass
`-I/usr/include/utmps` (in `CPPFLAGS`, or in `CFLAGS` for sysvinit) and `-lutmps -lskarnet`.

A consumer built without them compiles and links cleanly against musl's stubs, and its `who` or
`last` then reports no one.

`runlvl-replace.patch` makes `utmps-utmpd` keep a single record of the runlevel, the digit or
letter that names the mode the system is running in. The daemon replaces that record at each
change of runlevel, as glibc does. As a result `who -r` prints one line, and `runlevel` prints
the current runlevel rather than the one the machine booted into.

The socket paths are compiled in at their defaults, `/run/utmps/.utmpd-socket` and
`/run/utmps/.wtmpd-socket`, which are the paths `06_utmps.sh` serves.
