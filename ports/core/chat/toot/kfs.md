## About
toot is a Mastodon client for the terminal: a command line, and `toot tui`, a full-screen reader.

## Notes
Keep `runtime = python3-tomlkit`. toot imports it on every start, but from a submodule that the
[run-time needs](../../../../docs/kdos/03-architecture/packaging.md#run-time-needs) record does not
read, and [python3-tomlkit](#port-python3-tomlkit) is a build-only port. Without the line, a
prebuilt install stops with `No module named 'tomlkit'`.
