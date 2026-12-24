## About

Git is the distributed version control system: it records the history of a set of files so that
you can go back to any earlier state and share changes with other people. On KDOS it is a command
of its own. It is also the program that `git-lfs`, `tig`, `lazygit`, `git-cola`, `jujutsu`, `pass`
(which keeps its password store in a Git repository), `notmuch`, `helix` and the other ports that
name it in `depends` run.

Git has no `configure` step in this recipe. Its `Makefile` reads every choice as a make variable,
so the whole configuration is the `_mk` array in `build.sh`. The array is passed unchanged to the
main build and to `contrib/subtree`.

## Flags

- `gitexecdir=/usr/lib/git-core` — where the helper programs go. These are the `git-<command>`
  executables and scripts that `git <command>` runs, `git-remote-https` among them. Upstream's
  default is `$(prefix)/libexec/git-core`. `git --exec-path` prints the directory a given `git`
  uses.
- `perllibdir` — the directory for Git's Perl modules (`Git.pm` and the rest), which the Perl
  commands such as `git send-email` load. It is set to what Perl reports as its own
  `installvendorlib`, `/usr/share/perl5/vendor_perl`. Git writes the directory into a `use lib`
  line at the top of each of its Perl commands, so they find the modules wherever they are. This
  location is also on `@INC`, the list of directories Perl searches for modules, so any other
  Perl program can `use Git`. Upstream's default, `$(prefix)/share/perl5`, is not on `@INC`.
- `PYTHON_PATH=/usr/bin/python3` — the interpreter written into the `#!` line of `git-p4`, Git's
  one Python command. The `#!` line is the first line of a script and names the program that
  runs it. Upstream's default is `/usr/bin/python`.
- `NO_REGEX=NeedsStartEnd` — build Git's own copy of the GNU regex engine, in `compat/regex`,
  instead of using the C library's. Git needs the `REG_STARTEND` flag, which the `<regex.h>` of
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS uses, does not
  define. Without this switch `git-compat-util.h` stops the compile with "Git requires
  REG_STARTEND support. Compile with NO_REGEX=NeedsStartEnd". Any non-empty value turns the
  switch on. `NeedsStartEnd` is the value upstream's `config.mak.uname` uses for the systems that
  need it.
- `NO_TCLTK=Yes` — do not install `gitk` or `git gui`, which are Tcl/Tk programs. Tk is built in
  `42_graphics`, and Git in `30_foundation`, so Tk is not there when Git is built.
- `NO_RUST=Yes` — build without the parts of Git written in Rust, using their C versions. Rust is
  built in `31_compilers`, the phase after this one, so there is no `cargo` in the chroot when
  Git is built.
- `USE_LIBPCRE2=Yes` — link PCRE2 for Perl-compatible regular expressions. `git grep -P`,
  `git log --perl-regexp` and `grep.patternType=perl` need it.
- `install-man` — the target that builds and installs the manual pages, with `asciidoc` and
  `xmlto`, both in `depends`. `make install` alone installs none.

## Notes

The second `make`, in `contrib/subtree`, builds and installs `git subtree` and its manual page.
`git subtree` is shipped in Git's source but not built by the top-level Makefile.

`git svn` and `git cvsserver` are removed from the package after the install, with their manual
pages and the `Git::SVN` modules. Git's Makefile has no switch to leave them out, and neither can
start here. `git svn` needs Subversion's Perl bindings (`SVN::Core`) and `git cvsserver` needs
DBI with its SQLite driver, and none of them is a port.

`git cvsimport`, `git cvsexportcommit` and `git archimport` stay. They start, and run the
`cvsps`, `cvs` or `tla` program their work needs, none of which is a port either.

`build.sh` installs two shell files from `contrib/completion`:

- `git-completion.bash` goes to `/usr/share/bash-completion/completions/git`, where
  bash-completion loads it the first time `git` is completed.
- `git-prompt.sh` goes to `/usr/share/git`, for a prompt to source. Nothing sources it by
  default.

The zsh completion in the same directory is not installed. As `site-functions/_git` it would come
first in zsh's `fpath`, the list of directories zsh searches for its functions. It would then
shadow zsh's own, fuller `_git` with a wrapper around the bash one.
