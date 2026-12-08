## About

scdoc turns manual pages written in its own small markup into roff, the format the `man` command
reads. Projects from the Wayland and sway world write their pages this way, so scdoc is a build
dependency of `waypipe` and others, and of `kmod` and `muon`. It is one C program with no
dependencies and no configure script: a plain Makefile builds it.

It also installs `scdoc.pc`, a pkg-config file, which is how one package tells the build of
another where it is installed. The `scdoc` variable in that file names the program. A meson
project finds scdoc with `dependency('scdoc', native: true)`, reads the variable with
`get_variable(pkgconfig: 'scdoc')` and runs the program it names. The path written there is
therefore the one every such build runs.

## Flags

- `PREFIX=/usr` — The directory the Makefile installs under, which is `/usr/local` unless it is
  given. `build.sh` passes it to both `make` calls, because each one uses it. The first call
  writes it into `scdoc.pc` as that file is generated; without it there, `scdoc.pc` would name
  `/usr/local/bin/scdoc`. The second call derives `BINDIR`, `MANDIR` and the pkg-config directory
  from it for the install.
