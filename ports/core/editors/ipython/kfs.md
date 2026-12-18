## About

IPython is an interactive Python shell: a prompt where you type Python and see each result. It
adds completion as you type, syntax highlighting and a history kept across sessions. `?` and `??`
show an object's documentation and source, and the `%` magic commands time code, run files and
call the shell.

Jupyter's Python kernel and Spyder's console are built on it, so
[python3-ipykernel](#port-python3-ipykernel), [spyder](#port-spyder),
[jupyterlab](#port-jupyterlab) and several other Python ports depend on it.

The port installs IPython with the pure-Python packages it needs that no other port provides, its
manual page, and a desktop entry, *Python Shell*, that opens it in a terminal.

## Notes

- **The bundle's packages are named one by one.** The
  [vendor bundle](../../../../docs/kdos/06-reference/glossary.md#vendor-bundle) holds IPython's
  whole dependency set as source distributions (packages shipped as source code), with the build
  backends they need. A build backend is the tool that turns a Python package's source into
  something pip can install. `build.sh` installs with `--no-deps`, which tells pip not to work out
  dependencies itself, and names each package that no other port provides (`jedi`, `parso`,
  `prompt-toolkit`, `traitlets`, `pexpect` and the rest) plus IPython itself. Pygments, psutil and
  wcwidth are imported by other programs too, so they are ports of their own in `depends`, and the
  bundle's copies of them are never installed. If pip resolved the dependencies instead, it would
  package whatever the build root happened to lack, and which package owned those three would
  follow build order. The rule is in
  [The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).
- **Nothing is installed into the build root.** pip builds each source distribution in an isolated
  environment. The backends for it (setuptools, flit-core, hatchling, poetry-core and their
  helpers) also come from the bundle, through `--no-index --find-links=vendor`.
  `--ignore-installed` keeps pip from touching the copies already in the build root.
- **A new IPython can need a new name in the list.** When a version adds a dependency, the bundle
  that `ports/fetch` makes carries it. `build.sh` still installs only what it names, so the
  package would lack the module and `ipython` would fail on its import.
