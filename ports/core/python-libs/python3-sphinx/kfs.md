## About
Sphinx is the documentation generator of the Python world and of many C and C++ projects. It
reads documentation written in reStructuredText, a plain-text markup language, or in Markdown
through MyST, and builds HTML, LaTeX, EPUB or manual pages from it. It installs four commands:
`sphinx-build`, `sphinx-quickstart`, `sphinx-apidoc` and `sphinx-autogen`.

In KDOS it is a manual-page generator. [llvm](#port-llvm), [clang](#port-clang),
[lldb](#port-lldb), [cmake](#port-cmake), [mpd](#port-mpd), [flashrom](#port-flashrom),
[btrfs-progs](#port-btrfs-progs), [ghc](#port-ghc), [notmuch](#port-notmuch), [khal](#port-khal)
and others build their manual pages with Sphinx's man builder. A recipe that uses Sphinx ships
that builder's output alone; see [Manual pages](../../../../docs/kdos/05-developer/writing-ports.md#manual-pages).

The port is unusual in where it installs, and the reason is file ownership:

- Sphinx needs a closure of Python packages that are not ports: the default theme alabaster,
  Babel, the `sphinxcontrib-*` builders, `myst-parser` and `sphinx-argparse`, among others. A
  closure is every package it depends on and every package those depend on in turn.
- Some packages it needs, such as requests and urllib3, are ports already, installed in
  `site-packages` (the directory Python loads installed modules from) by a later phase.
- Two packages owning one path is a conflict kpkg refuses ([Who owns a file](../../../../docs/kdos/03-architecture/packaging.md#who-owns-a-file)).

So Sphinx and that whole closure go into a prefix of their own, `/usr/lib/python3-sphinx`. The
commands in `/usr/bin` are a small launcher that puts the prefix on `PYTHONPATH`, the variable
that lists extra directories for Python to search. The closure is the recipe's `pypackages` list,
vendored as source distributions (see
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys)).

## Flags
- `--find-links=vendor` — Tells pip, Python's package installer, to look for packages in the
  unpacked `vendor` directory, the only place pip looks with `--no-index`. The `pip3` line names
  every member of the closure explicitly, with `.` for Sphinx itself, and `--no-deps` keeps pip
  from adding anything the recipe did not name.
- `--no-build-isolation` — Builds Sphinx and each member of the closure with the build backends
  already installed in the build root, where pip would otherwise set up a temporary environment
  for each. A build backend is the Python package that turns a source tree into an installable
  one. The closure builds with flit_core, hatchling, hatch-vcs and setuptools, which is why
  [python3-flit-core](#port-python3-flit-core), [python3-hatchling](#port-python3-hatchling),
  [python3-hatch-vcs](#port-python3-hatch-vcs) and [python3-setuptools](#port-python3-setuptools)
  are in `depends`.
- `--prefix=$_home` — Installs under `/usr/lib/python3-sphinx` instead of `/usr`. The modules
  go in that prefix's own `lib/python3.*/site-packages` and the entry points, the scripts that
  start each command, in its `bin`. Nothing of the closure lands in the interpreter's
  `site-packages`.
- `-b man` — Builds Sphinx's own manual pages with the man builder: `sphinx-build.1`,
  `sphinx-quickstart.1`, `sphinx-apidoc.1`, `sphinx-autogen.1` and `sphinx-all.1`, the whole
  manual as one page.
- `-D` — Overrides a setting from `conf.py`, a Sphinx project's configuration file. Here it sets
  `extensions` to `doc/conf.py`'s own list without `sphinx.ext.intersphinx`. That extension's
  only work in a man build is to download other projects' inventories. The build has no network,
  and every failed download would be a warning.
- `-d` — Sets where Sphinx keeps the doctree cache, its parsed copy of the documents. KDOS keeps
  it in `$SRC_ROOT/sphinx-doctrees`, beside the source tree and `$PKG` and inside neither. The
  pages themselves are written to `$SRC_ROOT/sphinx-man` and installed from there.
- `-q` — Prints only warnings and errors.

## Notes
`import sphinx` from a plain `python3` fails, because the interpreter does not search the
private prefix. This has two consequences:

- A build that probes for Sphinx as a Python module instead of running `sphinx-build` does not
  find it, and has to be pointed at the command.
- A program that imports Sphinx at run time has to add the prefix to its own path.
  [spyder](#port-spyder)'s package writes a `.pth` file naming the prefix's `site-packages`.

The launcher is one script, `/usr/bin/sphinx-build`, and the other three commands are links to
it. It works in three steps:

1. It asks `python3` for the `purelib` path of `/usr/lib/python3-sphinx` (its
   `lib/python3.<minor>/site-packages`).
2. It puts that path in front of `PYTHONPATH`.
3. It runs the entry point of the name it was called by from `/usr/lib/python3-sphinx/bin`.

The `for` loop in `build.sh` stops the build when one of those entry points is missing, so no
link can point at nothing.

The manual pages are built after the install, by the Sphinx just installed into `$PKG`. The build
finds it through the same `purelib` computation the launcher makes, so the build runs the packaged
copy at least once.
