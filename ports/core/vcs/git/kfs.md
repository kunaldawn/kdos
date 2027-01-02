## About

Git is the version control system, and the program `git-lfs`, `tig`, `lazygit`, `git-cola` and
`jujutsu` run.

## Flags

- `NO_REGEX=NeedsStartEnd` — musl's regex lacks `REG_STARTEND`, and the compile stops without this.
- `NO_TCLTK=Yes`, `NO_RUST=Yes` — Tk and Rust are built in later phases.
- `USE_LIBPCRE2=Yes` — For `git grep -P`.

## Notes

- `perllibdir` must be on Perl's `@INC`; upstream's default is not, and no other program could
  `use Git`.
- `build.sh` removes `git svn` and `git cvsserver`, whose Perl modules are not ports.
- Do not install the zsh completion: it would hide zsh's fuller one.
