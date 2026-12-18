## About

Anthy is a conversion engine for typing Japanese. You type a word by its sound in kana, the
phonetic Japanese scripts, and Anthy offers the kanji characters the word is written with
(kana-to-kanji conversion). anthy-unicode is the maintained fork of Anthy. It differs from the
original in two ways: its internal encoding is UTF-8 rather than EUC-JP, and it keeps a user's
files in `$XDG_CONFIG_HOME/anthy` (`~/.config/anthy` when that is unset) rather than `~/.anthy`.

In KDOS it is the library under [fcitx5-anthy](#port-fcitx5-anthy), the Japanese engine of the
input method. An input method is the program that turns keystrokes into text a keyboard cannot
type directly; see
[Input methods](../../../../docs/kdos/03-architecture/session.md#input-methods).
The package also installs the conversion dictionary, which the build compiles from the text
dictionaries in the source.

The source is GitHub's archive of the release tag, not the release tarball upstream attaches to
that tag. The `name::url` form of `source =` renames it to the `$name-$version` name kpkg
expects. A tag archive has no generated `configure`, the script that prepares the build for this
machine. So `build.sh` runs `autogen.sh` first, with `NOCONFIGURE=1` so that it only generates the
scripts and does not run them.

## Flags

- `EMACS=no` — Answers configure's `AM_PATH_LISPDIR` check before it runs, so configure looks for
  no Emacs, and the Emacs Lisp front end (a way to use Anthy from inside the Emacs editor) is
  neither compiled nor installed. Emacs is not a port. Without this answer, an `emacs` that
  happened to be on the build machine's path would change the package.

## Notes

The version this package reports is fixed when `autogen.sh` runs autoconf, the tool that
generates `configure`. It is not taken from the tag. The `AC_INIT` version in `configure.ac`
appends the output of `date +.%Y%m%d` at the time autoconf runs, unless the source marks itself as
a release, and this one does not. The version that `anthy-unicode.pc` and the library's version
call report therefore ends in the day the port was built, which need not match the date in the tag
the recipe names.
