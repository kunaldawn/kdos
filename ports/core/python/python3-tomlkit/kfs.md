## About
tomlkit is a Python library that reads and writes TOML, a plain-text format for configuration
files. It keeps the document's comments, ordering and formatting, so a program can change one
value in a file a person wrote and leave the rest as it was.

In KDOS it is in `30_foundation` because [python3-hatchling](#port-python3-hatchling) depends on
it. `hatchling version` uses it to read, and to rewrite, a version written directly in the
`[project]` table of a project's `pyproject.toml`. [picard](#port-picard), [toot](#port-toot),
[spyder](#port-spyder) and [python3-lsp-server](#port-python3-lsp-server) depend on it at run
time.

## Flags
- `--no-build-isolation` — Tells pip to build with the build backend already installed in the
  build root, not one it would fetch into a temporary environment. The backend is the library
  that turns the source into an installable package. tomlkit builds with poetry-core
  (`requires = ["poetry-core>=2.2.0"]`), so [python3-poetry-core](#port-python3-poetry-core)
  is in `depends`.
