## About
`texlive-doc` is the documentation half of [texlive](#port-texlive), the port of the TeX
typesetting tools. It holds the English manuals and examples of every TeX Live package that port
ships, under `/usr/share/texmf-dist/doc`, where `texdoc`, TeX Live's documentation finder, looks
for them. It compiles nothing.

`42_graphics` builds it after `texlive`, and the
[binhost](../../../../docs/kfs/17-appendices/glossary.md#binhost) carries it. `ports/base` does
not name it, so the image does not carry it, and `sudo kdos update install texlive-doc` adds it to
a machine.

The package-time prune removes every PDF and HTML file under that directory. Built as the tree
stands, the package therefore holds the examples and the plain-text and source files, and `texdoc`
still has no PDF to open; see
[`texdoc` finds no manuals](../../../../docs/kdos/06-reference/known-gaps.md#texdoc-finds-no-manuals-and-html-and-pdf-manuals-are-not-installed).

## Notes
- **The same cut as texlive.** This port reads the same texmf tarball and `texlive.tlpdb`, the
  TeX Live package database, as the `texlive` port. It takes the same closure: the packages
  `TL_ROOTS` names and everything they depend on, following each package's `depends` in the tlpdb
  and skipping the per-platform `.ARCH` packages. `TL_ROOTS` must equal the texlive recipe's.
  Otherwise `texdoc` lists packages whose manuals are missing, and this port ships manuals for
  packages that are not installed. The two share `group = texlive`, so they are bumped together.
- **What is kept.** For each selected package, the build takes the files its tlpdb record lists
  as documentation under `texmf-dist/doc/`. It moves each one for which the tlpdb marks no
  language, or English, from the unpacked texmf tree into `$PKG/usr/share`. The manual pages and
  info files under `doc/man` and `doc/info` are skipped: `texlive` installs those into
  `/usr/share/man` and `/usr/share/info`. So is the Java bytecode (`.jar`, `.class`) a few
  packages' examples carry, which nothing here compiled. A file the tlpdb names that the tarball
  lacks stops the build.
- **Three sources, no compiler.** The texmf tarball is the first source, so it is unpacked into
  `$SRC`. The installer tarball supplies `tlpkg/TeXLive`, the Perl modules (`TeXLive::TLPDB`)
  that the Perl block in `build.sh` reads the database with. The tlpdb bundle, made by hand, is
  described in
  [A bundle no tool writes](../../../../docs/kdos/05-developer/writing-ports.md#a-bundle-no-tool-writes).
  The Perl block prints how many packages and files it moved.
- **Licence texts.** `/usr/share/licenses/texlive-doc` holds the same five texts as texlive's.
  All are taken from the texmf tree and the installer, since this port has no source tarball:
  urlbst's copy of the GPL 2, LaTeX's `lppl.txt`, the opening nine lines of `plain.tex` for
  Knuth's terms, `LICENSE.TL` and `LICENSE.CTAN`. They are installed before the Perl block,
  because that block moves documentation files such as `lppl.txt` out of `$SRC`.
