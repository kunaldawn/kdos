## About

[Jujutsu]{.idx}, the `jj` command, is a version control system on top of ordinary git repositories.
`jj op restore` puts a repository back to any earlier moment. It runs [git](#port-git) to fetch and
push.

## Flags

- `OPENSSL_NO_VENDOR=1` — Makes a later version that needs OpenSSL link the port; this bundle has no
  such crate.
- `--bin jj` — Leaves out the workspace's helper programs.

## Notes

The program just built writes the manual pages and completions, so a `jj` that cannot run fails the
build there.
