## About
bat prints a file to the terminal as `cat` does, and adds syntax highlighting, line numbers and a
Git change gutter, a margin that marks the lines Git reports as changed.

On KDOS it is also the reader of manual pages. `/etc/bash.bashrc` aliases `cat` to `bat
--paging=never --style=plain` and, where the port's pager script exists, sets `MANPAGER` to it.
`MANPAGER` is the variable that tells `man` which program shows a page.

The syntax and theme sets bat highlights with are compiled during this build. They are built into
the program and also installed under `/usr/share/bat/assets`, where [delta](#port-delta) and
[presenterm](#port-presenterm) take theirs from.

## Flags
- `BAT_ASSETS_GEN_DIR="$SRC/gen"` — Where bat's build script writes the manual page and the
  shell completions it renders from templates. The default is cargo's `OUT_DIR`, a directory
  under `target/` with a hash in its name, which no install line can name. With the variable set,
  the page and the completions are installed from `gen/assets/`.
- `--source=assets`, `--target=assets` — Compile the syntax and theme sets from the unpacked
  grammars into `assets/`, the directory bat's `include_bytes!` reads; `include_bytes!` is the
  Rust macro that copies a file into the program at compile time. `--blank` goes with them so
  that nothing from bat's own embedded sets is merged in, and `--acknowledgements` so that the
  licence texts are collected. `--source` stays relative: a syntax set records each grammar's
  path as given, and an absolute one would put the build directory into the set's bytes.

## Notes
Three archives make the build:

- The release tarball. It carries bat's highlighting sources as empty git submodules, directories
  that stand for other repositories and are not filled in a release archive.
- `bat-assets-<version>.tar.xz`. It is those submodules at the tag's pinned commits, cut down to
  the grammars, themes and licence files the set compiler reads. No tool writes it, so it is
  remade by hand on a version bump with the commands in
  [A bundle no tool writes](../../../../docs/kdos/05-developer/writing-ports.md#a-bundle-no-tool-writes).
- `bat-vendor-<version>.tar.xz`. It holds the crates, the Rust libraries bat depends on, from
  `cargo vendor`.

`build.sh` unpacks the assets over the empty directories and applies upstream's own
`assets/patches` to them.

The build runs cargo twice. The first build makes a `bat` that can compile sets. `bat cache
--build` then writes `syntaxes.bin`, `themes.bin` and `acknowledgements.bin`. The second build
embeds them, recompiling only the bat crate.

The tree's environment makes `git2` and `onig_sys` link the system [libgit2](#port-libgit2) and
[oniguruma](#port-oniguruma). `build.sh` checks the binary NEEDs both libraries, which means the
program lists them as shared libraries to load when it starts. A crate that falls back to
compiling its bundled copy fails that check and stops the build.

`/usr/libexec/bat/man-pager` is the pager script. `man` writes bold and underline as escape
sequences and overstrikes. The script strips them and hands the plain page to `bat -l man -p`,
which highlights it. It is a script rather than a pipeline in `MANPAGER` because mandoc's `man`
splits `MANPAGER` on spaces and runs it with no shell.

mandoc hands the pager one argument, the rendered page as a temp file (`/tmp/man.XXXXXXXXXX`),
and sets no variable naming the page, so there is no page name to give `bat --file-name`. The
script feeds bat the page on standard input, and the pager bat starts shows no file name. Without
bat, `/etc/bash.bashrc` gives `less` a prompt of the position alone, for the same temp file.
