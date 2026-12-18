## About
GNU which tells you which program a command name would run. It searches the directories in
`$PATH` in order and prints the full path of the program it finds.

It is part of the userland every `build.sh` runs in, the set of basic command-line programs.
Configure scripts and build systems call `which` to find tools, and on KDOS that is always this
program, so `30_foundation` installs it in its first run, ahead of every
[shelf](../../../../docs/kdos/06-reference/glossary.md#shelf).

Its build is upstream's configure with only the prefix set.
