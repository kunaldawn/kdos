## About
Sphinx turns documentation in reStructuredText or Markdown into HTML or manual pages. In KDOS it makes
the manual pages of [llvm](#port-llvm), [cmake](#port-cmake), [mpd](#port-mpd) and others.

## Flags
- `--prefix=$_home` — install under `/usr/lib/python3-sphinx`; some of the packages Sphinx brings are
  also ports, and kpkg refuses a file two packages own.
- `-D` — sets `extensions` for Sphinx's own manual pages without intersphinx, which downloads.

## Notes
`import sphinx` from a plain `python3` fails, because that prefix is not on Python's path. A build that
looks for Sphinx as a module has to be pointed at the `sphinx-build` command. A program that imports it
adds the prefix itself, as [spyder](#port-spyder) does with a `.pth` file.

`--no-deps` installs only what the `pip3` line names. A new dependency has to go into `pypackages` and
onto that line.

Every command in `/usr/bin` is a link to one launcher, which sets `PYTHONPATH` and runs the command of
its own name. A new command needs a link.
