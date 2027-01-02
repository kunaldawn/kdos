## About
Loads environment variables from a project's `.envrc` when the shell enters the directory, and removes
them when it leaves. fish uses it at once. A bash user adds `eval "$(direnv hook bash)"` to `~/.bashrc`.

## Flags
- `GO_LDFLAGS="-s -w"` — The variable that the makefile passes to `-ldflags`. Give it to the install too,
  which can build the program again.
