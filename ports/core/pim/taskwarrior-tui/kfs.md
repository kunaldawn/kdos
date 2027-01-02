## About

taskwarrior-tui is a full-screen view of [Taskwarrior](#port-taskwarrior)'s tasks. It runs `task`
for every query and change, so `taskwarrior` is in `depends`.

## Notes

The desktop entry is `NoDisplay=true`, because the program exits at once until `task` has written a
`~/.taskrc`. Run `task` once first.
