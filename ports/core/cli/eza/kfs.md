## About
eza lists files as `ls` does, with colours, icons, a tree view and each file's Git status.

## Flags
- `-M source=v$version` — give [lowdown](#port-lowdown) the version for the manual pages' header;
  the sources carry only a placeholder.

## Notes
The `readelf` line stops the build when the `git2` crate compiled its own
[libgit2](#port-libgit2). It names the library's soname: change it when that moves.
