## About
[wimlib]{.idx} reads, writes and mounts Windows Imaging (WIM) archives, with the `wimlib-imagex`
command. [impression](#port-impression) uses it to split a Windows installer when it writes one to a
USB drive.

## Patches
- `pc-fuse3.patch` — makes `wimlib.pc` name `fuse3`, which is the module the [fuse](#port-fuse) port installs, and not `fuse`.

## Notes
The last line of `build.sh` fails the build when `wimlib.pc` names a module the tree does not have.
