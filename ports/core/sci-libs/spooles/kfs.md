## Notes
The tarball has no wrapping directory, so `build.sh` unpacks it again unstripped. Make runs `-j1`:
each makefile updates one archive member per object, and parallel `ar` runs corrupt the archive. One
shared library carries the serial and the threaded solvers.
