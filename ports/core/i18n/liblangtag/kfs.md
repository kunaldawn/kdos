## About

liblangtag is a library for working with BCP 47 language tags, the short codes that name a
language and, where needed, its script and region (`en-GB`, `zh-Hant-TW`, `sr-Latn`). It parses,
validates, matches and canonicalises them against the IANA language subtag registry and the CLDR
data it carries. [libetonyek](#port-libetonyek) uses it for the languages of the text in iWork
documents. `liblangtag-gobject` is the GObject wrapper, with an introspection typelib, the file
that lets other programming languages call the library.

## Flags

- `--disable-static` — Builds the shared library only. Nothing links the static archive.
- `--disable-test` — Builds no unit tests, which need the `check` framework.
- `--enable-introspection=yes` — Builds `liblangtag-gobject` and its `LangTag-0.6` typelib, and
  requires [gobject-introspection](#port-gobject-introspection). Upstream's `auto` drops the
  GObject library silently when the scanner is missing.
- `--disable-gtk-doc` — Does not regenerate the gtk-doc API reference. The tarball carries it
  already built, and `make install` installs that copy under
  `/usr/share/gtk-doc/html/liblangtag`, which the package keeps.

## Notes

The source is LibreOffice's mirror of the release tarball, the same file upstream's GitLab release
links. The recipe uses it because the tag archive GitLab generates has no `configure`.

`configure` looks for `locale.alias` under the locale directory and builds its alias table from
it when it is there. Otherwise the library uses the table shipped in the source. The subtag
registry XML is rebuilt from the registry text in the tarball by a small program the build
compiles. Nothing is downloaded.

The BCP 47 extensions (`-t-` transformed content and `-u-` Unicode locale) are modules the library
opens at run time from `/usr/lib/liblangtag`.
