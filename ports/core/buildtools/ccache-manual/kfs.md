## About

This port is ccache's manual page, `ccache(1)`, and nothing else. A manual page is the reference
text the `man` command shows for a program. It is a port of its own because of the order things are
built in:

- ccache itself is built in `30_foundation`, where every later CMake build can use it.
- The manual is written in AsciiDoc, a plain-text markup. The tool that turns it into a manual
  page, `asciidoctor`, is built in `31_compilers`, a later
  [phase](../../../../docs/kfs/17-appendices/glossary.md#phase).

ccache's own `ENABLE_DOCUMENTATION` switch builds the HTML manual and the page together and has no
manual-page-only form. So the `ccache` port turns it off, and this port, in the later phase, builds
the page from the same tarball (see
[Manual pages](../../../../docs/kdos/05-developer/writing-ports.md#manual-pages)).

## Flags

- `doc/scripts/generate-manpage` — upstream's script, run with the arguments ccache's
  `doc/CMakeLists.txt` gives it for the manual page. In order they are: the `asciidoctor` program,
  a `pandoc` slot, the stylesheet, the version, the input `doc/manual.adoc` and the output. The
  recipe fills the pandoc slot with `""`, an empty value, which the page script never reads;
  pandoc is used only for ccache's Markdown output. The script runs `asciidoctor -b manpage` and
  then `perl -pe` with a substitution meant to turn monospace text into bold. The script's quoting
  hands perl that program wrapped in single quotes, which makes it a string constant rather than a
  substitution, so it changes nothing. The installed `ccache.1` keeps asciidoctor's `\f(CR`
  monospace font changes.

## Notes

The source is the `ccache` port's tarball, with the same `sha256` checksum, filed under this
port's name (`ccache-manual-<version>.tar.xz`).

The page prints this recipe's `$version` as the version it documents. It is right only while the
two recipes carry the same `version`, so a bump of `ccache` is a bump of this port too.
