## About
skalibs is the general-purpose C library from skarnet.org. It installs as `libskarnet`, and every
other skarnet program is written on top of it. In KDOS it is there for three other ports:

- [utmps](#port-utmps) is the login-records service. `who`, `last`, `login` and the rest read and
  write their records through it (see
  [Login records](../../../../docs/kdos/03-architecture/boot-and-init.md#login-records)).
- [execline](#port-execline) and [s6](#port-s6) supply `s6-ipcserver`, `s6-setuidgid` and
  execline's `cd`, which run utmps' two daemons (programs that stay running in the background).

Every program built against utmps also links libskarnet. [coreutils](#port-coreutils), for
example, passes `LIBS="-lutmps -lskarnet"`.

Many packages generate their `configure` script with a tool called autoconf. skalibs does not: its
`configure` is skarnet's own shell script, with its own options and defaults.

## Flags
- `--prefix=/usr` — Install under `/usr`. This configure's own default prefix is `/`, which would put
  the shared library in `/lib`.
- `--enable-pkgconfig` — Install `libskarnet.pc`, the small file that tells the `pkg-config` tool
  where a library is and how to link it. Upstream leaves it out by default. utmps, execline and s6
  are configured with `--with-pkgconfig` and find skalibs through it.
- `--disable-rpath` — Do not embed an `RPATH` in the shared library. An `RPATH` is a directory
  recorded inside a binary for the loader, the program that finds a binary's shared libraries when
  it starts, to search. Upstream records the library directory by default. With `--prefix=/usr`
  that entry would be `/usr/lib`, which the loader searches anyway, and the package lint warns
  about such an entry (see
  [The package lint](../../../../docs/kdos/03-architecture/packaging.md#the-package-lint)).

## Notes
The package installs `/usr/lib/skalibs/sysdeps`. This is the record of what `configure` found on
this system. The configure scripts of utmps, execline and s6 read it from there by default and
build against what it records.
