## About
pluggy is a Python library that lets a program be extended by plugins. The host program declares
hook specifications, which are the points where a plugin may step in. Plugins register
implementations of those hooks, and pluggy calls them and collects their results. It is the
plugin framework at the core of pytest, tox and devpi.

In KDOS, [python3-hatchling](#port-python3-hatchling) loads its build hooks, version sources and
builder plugins through pluggy. That is why this port is in `30_foundation` with the rest of the
packaging chain. [ocrmypdf](#port-ocrmypdf) uses it for its plugins, and
[python3-lsp-server](#port-python3-lsp-server) depends on it too.

## Flags
- `--no-build-isolation` — Tells pip to build with the packages the build root already holds.
  Without it, pip would fetch the project's build requirements into a temporary environment,
  and the build has no network to fetch them from. pluggy builds with setuptools and takes its
  version from setuptools-scm (`requires = ["setuptools>=65.0", "setuptools-scm[toml]>=8.0"]`),
  so [python3-setuptools-scm](#port-python3-setuptools-scm) is in `depends` and is built first.
