## About
[TeX Live]{.idx} is the TeX distribution: the engines, LaTeX, the tools, and a fixed set of macro
packages and fonts. [LyX](#port-lyx) and [TeXstudio](#port-texstudio) need it.
[texlive-doc](#port-texlive-doc) holds the documentation.

## Flags
- `--disable-native-texlive-build` — the default refuses every system library.
- `--disable-multiplatform` — installs in `/usr/bin` and `/usr/lib`, not in a directory per platform.
- `--disable-missing` — stops configure when a program would be left out for a missing library.
- `--with-banner-add=/KDOS` — puts the name in the version that every log shows.
- `--disable-xindy` — xindy needs CLISP, which is not a port.
- `--with-system-icu` — this and the other `--with-system-` switches use the ports, not the copies under
  `libs/`.

## Patches
- `texmfmp-fix-format-specifier.patch` — corrects two `%d` to `%ld` in an error message of web2c.
- `dvisvgm-cxx20.patch` — makes dvisvgm compile as C++20, which is GCC's default standard.
- `texmfcnf.patch` — sets `TEXMFROOT` and `TEXMFLOCAL` in the installed `texmf.cnf` to fixed paths under `/usr/share`, so that kpathsea finds the trees.

## Notes
**The cut.** `TL_ROOTS` names the packages, and the Perl block adds all they depend on. It writes the
format, font-map and hyphenation lists for those packages only, because `fmtutil` and `updmap` fail
on a package that is not there. texlive-doc must have the same `TL_ROOTS`.

**The package database** must be of the release's own svn tag. It is
[a bundle made by hand](../../../../docs/kdos/05-developer/writing-ports.md#a-bundle-no-tool-writes).

**Removed.** `tlmgr`, because kpkg owns the files. Every `.jar` and the commands that run one, because
nothing here compiled them. Three scripts for Python 2 and SNOBOL, which fail `testing/linkcheck.py`.

**Order.** Install the licence texts before the cut, which moves `plain.tex` away. Run `mktexlsr` last.

**Fonts.** `09-texlive-fonts.conf` is not enabled. Enabled, it would put every TeX font in every
application's font list.

`latexindent` needs [perl-yaml-tiny](#port-perl-yaml-tiny) and
[perl-file-homedir](#port-perl-file-homedir) when it runs.
