## About

[lazygit]{.idx} is a terminal interface to [git](#port-git), for staging single lines, committing,
branching and rebasing from the keyboard. [tig](#port-tig) reads a repository; lazygit acts on one.

## Flags

- `-X main.version=$version` — The program would otherwise report `unversioned`.

## Notes

`build.sh` also installs Dolphin's *Git Status Here*. Keep it in this port: KIO does not check
`TryExec` in a service menu, so elsewhere it would show without lazygit.
