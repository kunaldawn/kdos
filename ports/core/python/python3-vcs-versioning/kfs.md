## About
vcs-versioning works out a Python package's version from version control, the system that records
a project's history. It reads the tags and distance of a Git, Mercurial or Jujutsu checkout: the
last release tag and the number of commits since it. Where there is no checkout, it falls back to
the metadata carried by a source distribution, the source archive a Python project publishes. It
installs a `vcs-versioning` command and the entry points through which version schemes and file
finders are plugged in.

[python3-setuptools-scm](#port-python3-setuptools-scm) is built on it, and is the one port in the
tree that depends on it. [python3-hatch-vcs](#port-python3-hatch-vcs) is built on setuptools-scm
in turn. Through those two, vcs-versioning is part of the build of every port that builds with
either.

## Flags
- `--no-build-isolation` — Build with what the build root already holds. Without the flag, pip
  would fetch the build requirements into a temporary environment. vcs-versioning builds with
  setuptools and needs packaging at build time (`requires = ["setuptools>=45",
  "packaging>=26.2"]`). Both are ports, named in `depends`.
