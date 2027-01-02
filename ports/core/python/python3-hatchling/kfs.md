## About

hatchling is the build backend of the Hatch project. [python3-hatch-vcs](#port-python3-hatch-vcs),
part of [python3-sphinx](#port-python3-sphinx)'s dependencies, and the Jupyter modules build with
it.

## Notes

hatchling builds itself, and pip does not miss its run-time dependencies under
`--no-build-isolation`. Keep [python3-packaging](#port-python3-packaging),
[python3-pathspec](#port-python3-pathspec), [python3-pluggy](#port-python3-pluggy),
[python3-tomlkit](#port-python3-tomlkit) and
[python3-trove-classifiers](#port-python3-trove-classifiers) in `depends`.
