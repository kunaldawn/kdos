## About
GNU libtool is a helper for building shared libraries, the libraries that many programs load at
run time. Each platform has its own way of building and linking them, and libtool hides the
differences behind one script.

A package that uses it carries a file called `ltmain.sh` and libtool's macros, copied in by
`libtoolize`, and its configure writes a `libtool` script from them.

Some recipes regenerate their build system with `autoreconf -i`. On a project whose `configure.ac`
uses those macros, that command runs `libtoolize` from this port, whether or not the recipe names
libtool in `depends`. That is why `30_foundation` installs it in its opening run, ahead of the
ports that need it. The opening run is the list of ports the phase installs before anything else;
see [The pinned run](../../../../docs/kfs/06-foundation/intro.md#the-pinned-run).

The port also installs `libltdl`, a portable wrapper around `dlopen`, the C library function
that loads a library into a running program. Some programs load their plugins through it.

## Notes
libtool writes a `.la` file, a small text description, beside each library it builds. kpkg, the
KDOS package tool, removes these files from every package itself, so no recipe deletes them (see
[Anatomy of a kpkg install](../../../../docs/kfs/04-chroot/kpkg-install.md)).

A configure script generated with libtool's macros looks for [file](#port-file), which the same
opening run installs. On x86-64 Linux it runs `file` on a test object to learn whether the
compiler produces 32-bit code, which needs a different linker emulation. When `file` is missing,
the check reads nothing and the linker is left as it is.
