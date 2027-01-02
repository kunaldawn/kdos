## Notes

The build runs `make -j1`; the makefile declares no order between Fortran modules, and a parallel
build compiles a module's user before its `.mod` file exists.
