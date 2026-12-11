## About
[attrs]{.idx} is a Python library that writes the repetitive parts of a class for you. You
declare the attributes, and attrs generates `__init__`, `__repr__`, comparison and hashing from
them, with validators and converters on each attribute.
[python3-jsonschema](#port-python3-jsonschema), [python3-referencing](#port-python3-referencing),
[deluge](#port-deluge), [vdirsyncer](#port-vdirsyncer) and [spyder](#port-spyder) are among the
ports that import it.

## Notes
attrs builds with three tools: hatchling, hatch-vcs and hatch-fancy-pypi-readme. The first two
are ports in `depends`. The third, a hatchling plugin that assembles the long description, is not
a port. It is the one entry of the recipe's `pypackages`, so it comes in the vendor bundle.

`build.sh` installs the plugin from the bundle into `$SRC_ROOT/backends` and puts that directory
on `PYTHONPATH`, where Python searches for modules, for the build. The plugin is then used, and
nothing of it lands in the build root or the package. See
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).

The other sdists (source archives of Python packages) in the bundle are the plugin's own build
requirements. This build does not use them, because both installs run with
`--no-build-isolation`.
