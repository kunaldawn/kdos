## About

gocryptfs keeps an encrypted directory and mounts a readable view of it through [fuse](#port-fuse).
Each file is encrypted on its own, so the directory can be synced or backed up.
[plasma-vault](#port-plasma-vault) uses it.

## Flags

- `CGO_ENABLED=1` — Adds the OpenSSL backend, about four times faster on a processor without AES
  instructions.
- `-X main.GitVersion=v$version` — Without it `gocryptfs -version` prints a placeholder.
- `-X main.BuildDate=offline` — A fixed string, so two builds are the same.

## Notes

Build into `out/`. `gocryptfs-xray` is also a directory of the source, and
`go build -o gocryptfs-xray` would write the program inside it. [lowdown](#port-lowdown) writes the
manual pages.
