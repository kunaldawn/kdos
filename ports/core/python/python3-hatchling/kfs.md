## About
hatchling is the build backend of the Hatch project. A build backend is the code pip calls to
turn a Python project's source into a wheel, the archive a Python package is installed from. A
project declaring `build-backend = "hatchling.build"` is built by hatchling, which has plugins
for version sources, build hooks and file selection.

Much of `30_foundation`'s Python block is its closure: the ports it needs, and the ports those
need in turn. Its run-time dependencies are [python3-packaging](#port-python3-packaging),
[python3-pathspec](#port-python3-pathspec), [python3-pluggy](#port-python3-pluggy),
[python3-tomlkit](#port-python3-tomlkit) and
[python3-trove-classifiers](#port-python3-trove-classifiers). Those in turn need flit_core,
setuptools-scm, poetry-core and calver to build.

With hatchling in place, [python3-hatch-vcs](#port-python3-hatch-vcs) and
[python3-sphinx](#port-python3-sphinx)'s closure can be built. So can, in later phases,
python3-scikit-build-core, the Jupyter modules, calibre, deluge, khal and radicale.

## Flags
- `--no-build-isolation` — Tells pip to build in the build root's own Python environment,
  rather than in a temporary one that pip fills. hatchling builds itself: its `pyproject.toml`
  declares no build requirement and names `hatchling.ouroboros`, from the source's own `src`,
  as the backend. That module reports hatchling's run-time dependencies as its build
  requirements. With no isolation, pip installs none of them, so they must already be in the
  build root, which `depends` sees to.
