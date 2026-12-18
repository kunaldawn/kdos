## About
toot is a Mastodon client for the terminal. It has two forms: a command line for posting, reading
and following, and `toot tui`, a full-screen timeline reader. The desktop entry opens `toot tui`
in a terminal.

## Notes
The recipe carries the line `runtime = python3-tomlkit`, which names a port that toot loads when
it runs. toot reads its settings file through `toot/settings.py`, and that file imports tomlkit
on every start.

The line is needed for two reasons. The import is in a submodule that the
[run-time needs](../../../../docs/kdos/03-architecture/packaging.md#run-time-needs)
record does not read. And [python3-tomlkit](#port-python3-tomlkit) is a build-only port. Without
the line, a prebuilt install would leave tomlkit out, and every `toot` command would stop with
`No module named 'tomlkit'`.
