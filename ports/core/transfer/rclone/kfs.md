## About

rclone copies and compares files between local directories and remote storage. `rclone check` proves
that a copy is complete. [deja-dup](#port-deja-dup) reaches cloud locations through it.
`rclone mount` runs [fuse](#port-fuse)'s `fusermount3`.

## Flags

- `-tags noselfupdate` — Leaves out a command that would overwrite the packaged program.
- `-X github.com/rclone/rclone/fs.Version=v$version` — Otherwise the version ends in `-DEV`.

## Patches

- `no-embedded-gui.patch` — Leaves out `rclone gui`, which embeds a prebuilt web bundle and has no build tag.
