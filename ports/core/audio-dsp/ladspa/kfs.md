## About

[LADSPA]{.idx} is a C interface for audio effect plug-ins. The SDK installs the header `ladspa.h`,
five example plug-ins in `/usr/lib/ladspa`, and `listplugins`, `analyseplugin` and `applyplugin`.
[rubberband](#port-rubberband), [mlt](#port-mlt), [fluidsynth](#port-fluidsynth),
[hydrogen](#port-hydrogen) and [easyeffects](#port-easyeffects) build against it.

## Flags

- `CFLAGS="$CFLAGS $mk $LDFLAGS"` — a variable on the `make` command line replaces the makefile's
  own, so `$mk` restates what the makefile needs; its link rules read `CFLAGS` and know no
  `LDFLAGS`.
- `INSTALL_PLUGINS_DIR` — with the two beside it, sends the install into `$PKG`; the makefile has no
  `DESTDIR`.

## Patches

- `fix-memleak-in-plugin-scanning.patch` — Frees the path buffer in `search.c` for a file that `dlopen` cannot load, which `listplugins` would leak.

## Notes

- Keep build and install two `make` runs. `INSTALL_PLUGINS_DIR` is compiled in as the default search
  path, so building in the install run would put the `$PKG` path in the programs.
- `$mk` keeps upstream's `-Werror`, so a new compiler warning stops the build.
