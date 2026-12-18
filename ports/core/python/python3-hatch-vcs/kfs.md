## About
hatch-vcs is a plugin for hatchling, a build backend (the code pip calls to turn a Python
project's source into an installable package). The plugin sets a project's version from version
control, such as git, by calling [python3-setuptools-scm](#port-python3-setuptools-scm). A
project that wants this lists hatch-vcs beside hatchling in its build requirements and sets
`[tool.hatch.version] source = "vcs"`.

In KDOS, [python3-sphinx](#port-python3-sphinx) needs it for part of its closure, the set of
ports it depends on directly or through other ports. Later phases build
python3-scikit-build-core, python3-urllib3, python3-attrs, python3-jsonschema, khal, deluge and
other ports with it.

## Flags
- `--no-build-isolation` — Tells pip to build with the backend already installed in the build
  root, rather than one pip would fetch into a temporary environment. hatch-vcs builds with
  hatchling (`requires = ["hatchling>=1.1.0"]`), so
  [python3-hatchling](#port-python3-hatchling) is in `depends`. setuptools-scm is there
  because hatch-vcs imports it when it runs.
