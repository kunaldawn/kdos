## About

[LADSPA]{.idx} is a plain C interface for audio effects. Each effect is a plug-in: a shared
object, which is a library file that another program, called the host, loads while it runs. The
LADSPA SDK is the reference for that plug-in API. It installs three things:

- `ladspa.h`, the header that any host or plug-in compiles against;
- five example plug-ins, in `/usr/lib/ladspa`;
- three commands: `listplugins`, `analyseplugin` and `applyplugin`. The last one runs a chain of
  plug-ins over a sound file, which it reads and writes through libsndfile.

In KDOS, [rubberband](#port-rubberband), [mlt](#port-mlt), [fluidsynth](#port-fluidsynth),
[hydrogen](#port-hydrogen) and [easyeffects](#port-easyeffects) build against it.

## Flags

- `CFLAGS="$CFLAGS $mk $LDFLAGS"`, `CXXFLAGS="$CXXFLAGS $mk $LDFLAGS"` — Pass the tree's compiler
  and linker flags to the SDK's makefile. It is a plain one with no `LDFLAGS`, and its link
  rules pass `$(CFLAGS)`. A variable given on the `make` command line replaces the makefile's
  own, so `$mk` restates what the makefile's `CFLAGS` holds: `$(INCLUDES)`,
  `-Wall -Werror -fPIC` and `-DDEFAULT_LADSPA_PATH=$(INSTALL_PLUGINS_DIR)`. `build.sh`
  single-quotes them so that make, not bash, expands them. The tree's release flags go in
  front, and the linker flags ride in the same variable to reach the link. Upstream's `-O2` is
  left to the tree's flags.
- `INSTALL_PLUGINS_DIR`, `INSTALL_INCLUDE_DIR`, `INSTALL_BINARY_DIR` — The makefile's three
  install directories. It has no `DESTDIR`, the usual variable for installing into a staging
  directory instead of the running system, so the install step points all three into `$PKG`
  instead.

## Patches

- `fix-memleak-in-plugin-scanning.patch` — Frees the path buffer in `search.c` for a directory entry that `dlopen` cannot load; without it, `listplugins`' directory scan leaks one buffer for every such file.

## Notes

- **Build and install must stay two `make` runs.** `DEFAULT_LADSPA_PATH` is the directory the
  tools search when the `LADSPA_PATH` environment variable is unset, and it is compiled into
  them from `INSTALL_PLUGINS_DIR`. The first run builds with the makefile's value,
  `/usr/lib/ladspa/`. The second run overrides the variable with the staging path, but only for
  the copy: it finds the binaries up to date and does not compile them again. Building in the
  install run would compile the `$PKG` path into the programs.
- **`-Werror` stays on.** `-Werror` makes the compiler treat every warning as an error. It is
  part of the makefile's `CFLAGS` that `$mk` restates, so a new compiler warning in this source
  fails the build.
