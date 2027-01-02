## Notes

`--with-system-libtommath` puts `TCL_WITH_EXTERNAL_TOMMATH` in `tcl.pc`, which yosys needs to
compile against tcl's public headers. `make` runs with `LD_LIBRARY_PATH` at the build directory,
because the bundled packages' configure runs the uninstalled `tclsh`.
