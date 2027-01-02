## About
bat prints a file as `cat` does, with syntax highlighting, line numbers and Git change marks. In an
interactive shell `cat` is an alias for it, and it shows the manual pages.

## Flags
- `BAT_ASSETS_GEN_DIR="$SRC/gen"` — write the manual page and completions to a fixed directory; the
  default has a hash in its name.
- `--source=assets` — stays relative, because each syntax set records the path as given and an
  absolute one would put the build directory in the program.

## Notes
The release archive has empty submodules in place of the grammars and themes.
`bat-assets-<version>.tar.xz` holds them, and no tool makes it: on a version bump remake it by hand
with the commands in
[A bundle no tool writes](../../../../docs/kdos/05-developer/writing-ports.md#a-bundle-no-tool-writes).

cargo runs twice: the first `bat` compiles the syntax and theme sets, and the second build embeds
them. [delta](#port-delta) and [presenterm](#port-presenterm) read the same sets from
`/usr/share/bat/assets`.

The `readelf` lines name the sonames of [libgit2](#port-libgit2) and [oniguruma](#port-oniguruma).
Change them when either library's soname moves.

`man-pager` is a script, not a pipeline in `MANPAGER`, because mandoc's `man` splits `MANPAGER` on
spaces and runs it without a shell.
