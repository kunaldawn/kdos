## About
This port is the shared build framework of the NetSurf project. It contains no program,
only these files:

- the makefile fragments that each NetSurf library's own `Makefile` includes: `Makefile.top`,
  `Makefile.tools`, `Makefile.subdir`, `Makefile.pkgconfig` and the per-compiler ones;
- the `testrunner.pl` test runner;
- upstream's CI script, `jenkins-build.sh`.

[libnsgif](#port-libnsgif), [libcss](#port-libcss), [libdom](#port-libdom),
[libhubbub](#port-libhubbub) and the other NetSurf libraries build with it.

## Notes
`make install` copies the files into `$PREFIX/share/netsurf-buildsystem`. The Makefile's own
`PREFIX` is `/opt/netsurf`, so the recipe passes `PREFIX=/usr`, and that is what puts the files in
`/usr/share/netsurf-buildsystem`.

A NetSurf library finds them through the variable `NSSHARED`, which each of their recipes exports
as that directory.

The recipe runs no plain `make` first. That target only prints usage; there is nothing to compile.
