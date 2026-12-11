## About

taskwarrior-tui is a terminal interface for [Taskwarrior](#port-taskwarrior), the command-line
to-do list. It shows a table of tasks that you filter, add to, edit and complete with single keys.

It does not read Taskwarrior's database itself. It only watches the file's modification time to
know when to refresh. Every query and change runs the `task` program, which is why `taskwarrior`
is in `depends` and why the two cannot disagree about a task.

It is built from its
[Rust vendor bundle](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

The package adds a desktop entry, "Tasks", which opens it in a terminal. The entry is
`NoDisplay=true`, so the application launcher never lists it: until `task` has written a
`~/.taskrc`, taskwarrior-tui exits at once. To start it, run `task` once in a terminal and accept
its offer to create `~/.taskrc`, then run `taskwarrior-tui` in the same terminal.
