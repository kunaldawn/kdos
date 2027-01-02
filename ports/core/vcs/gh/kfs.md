## About

[gh]{.idx} is GitHub's command-line client, for pull requests, issues, releases and Actions runs.

## Flags

- `GO_LDFLAGS="-s -w"` — Reaches the one `-ldflags` that upstream's `script/build.go` writes.
- `GH_VERSION=$version` — Otherwise the script asks `git describe`.

## Notes

Keep `HOME` and `GH_CONFIG_DIR` set for `gh completion`, or it reads the builder's own
configuration.
