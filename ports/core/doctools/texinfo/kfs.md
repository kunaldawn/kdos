## About
Texinfo is the GNU documentation system: `makeinfo`, the `info` reader, `install-info` and the TeX side.
Many GNU ports build their manuals with it. kpkg runs `install-info` to rebuild
[the shared index](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes) of info pages.

## Flags
- `--enable-perl-xs` — makes a failure to build the C extensions an error; the default falls back to a
  much slower parser.
- `PERL_EXT_CFLAGS="$CFLAGS"` — with `PERL_EXT_LDFLAGS`, gives those extensions the tree's flags, which
  they otherwise never see.

## Notes
`--enable-nls` needs [libintl](#port-libintl). Without it configure turns translation off and still
succeeds, so the `grep` after configure fails the build.
