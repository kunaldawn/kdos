## About

Incremental is the Twisted project's version library. Python projects use it to keep and
format their version number. It has three parts:

- a `Version` object that formats CalVer (calendar-based) and release-candidate numbers;
- the `incremental` command, which writes a project's `_version.py`;
- plugins that hand the version to setuptools and to hatchling, two tools that build Python
  packages.

It is on the `python` shelf because it is build tooling.
[python3-twisted](#port-python3-twisted) names it as the source of its version
(`[tool.hatch.version] source = "incremental"`), and hatchling loads the plugin through the
`hatch` entry point.

## Notes

Incremental builds with [python3-hatchling](#port-python3-hatchling) and reads its own version
from `src/incremental/_version.py`. At run time it imports
[python3-packaging](#port-python3-packaging), which is why that port is in `depends`.
