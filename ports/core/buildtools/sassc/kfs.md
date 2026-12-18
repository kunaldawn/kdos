## About

sassc compiles a Sass or SCSS file to CSS, the language that describes how web pages and some
desktop themes look. Sass and SCSS are two syntaxes of a stylesheet language that is translated
into CSS. sassc is the command-line driver for [libsass](#port-libsass), the library that does
the translation.

In KDOS it is a build tool: [breeze-gtk](#port-breeze-gtk) and
[kde-gtk-config](#port-kde-gtk-config) run it to build the Breeze GTK theme from its SCSS sources.

## Notes

The GitHub archive carries no `configure` script, so `build.sh` runs `autoreconf` first to
generate one. It runs it with `SASSC_VERSION` set to the recipe's version. Autoconf reads the
version from `version.sh`, which takes that variable before it tries `git describe` and a
`VERSION` file. The archive does not have that file, so without the variable `sassc --version`
reports `[na]`.

Upstream ships no manual page. `build.sh` generates `sassc(1)` from the built program's `--help`
with [help2man](#port-help2man), as Alpine does. The page's date comes from `SOURCE_DATE_EPOCH`,
so it is the same on every build.

repology matches one advisory against 3.6.2, CVE-2022-43357. It is a stack overflow in libsass's
selector code, and it reaches `sassc` only through the library it links. The fix is in libsass
3.6.6, the version of the [libsass](#port-libsass) port, so this build does not have it.
