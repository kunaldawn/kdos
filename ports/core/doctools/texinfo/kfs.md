## About

Texinfo is the GNU documentation system: a manual is written once as a `.texi` source and turned
into several formats. The port installs:

- `makeinfo` (`texi2any`), which builds info, HTML and plain-text manuals from `.texi` sources;
- the `info` reader;
- `install-info`;
- the TeX side (`texi2dvi`, `texi2pdf`, `texindex`).

Ports that build info manuals from their sources depend on it, among them the cross toolchains
for AVR, ARM and RISC-V, `bc`, `groff`, `R` and `octave`.

`install-info` matters to the package manager as well. The info directory index,
`/usr/share/info/dir`, is one of the shared indexes that `kpkgadd` and `kpkgdel` rebuild with it
after any install or removal that touches `/usr/share/info`; see
[Shared indexes](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes).

## Flags

- `--enable-perl-xs` — Builds the C (XS) extensions of `texi2any` without first probing whether
  they can be built. XS is Perl's way of loading compiled C code. Under the default probe, a
  failure turns the extensions off quietly and `makeinfo` runs on its pure-Perl parser, which is
  much slower on a large manual. With the switch, a toolchain problem fails the build instead.
- `--enable-nls` — Asks for translated messages. musl's C library has no GNU libintl, the library
  that looks translations up. Without the [libintl](#port-libintl) port, which is in `depends`,
  configure turns translations off and still succeeds; see Notes.
- `PERL_EXT_CFLAGS="$CFLAGS"` — The compiler flags for the XS extensions. Their subdirectory
  configures them with Perl's own recorded flags plus `PERL_EXT_CFLAGS`, and replaces the
  ordinary `CFLAGS` with that. Without this the tree's release flags never reach the XS code.
- `PERL_EXT_LDFLAGS="$LDFLAGS"` — The same for the linker flags of the XS extensions.

## Notes

`--enable-nls` only asks. Straight after the configure, `build.sh` runs a `grep` for
`#define ENABLE_NLS 1` in `config.h`, which reads what configure decided. The `grep` fails the
build when configure turned translations off anyway, as it does when `libintl` is missing.
