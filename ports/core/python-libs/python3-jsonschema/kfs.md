## About
[jsonschema]{.idx} checks JSON documents against a JSON Schema, a description of what a valid
document looks like. It supports drafts 3, 4, 6 and 7, 2019-09 and 2020-12, and installs the
`jsonschema` command.

A schema can point at another with `$ref`; jsonschema resolves those references through
[python3-referencing](#port-python3-referencing). It takes the published meta-schemas from
[python3-jsonschema-specifications](#port-python3-jsonschema-specifications).
[gnuradio](#port-gnuradio) and [python3-nbconvert](#port-python3-nbconvert) depend on it.

## Notes
jsonschema builds as [python3-attrs](#port-python3-attrs) does. Its build tools are hatchling
and hatch-vcs, which are ports, and the hatch-fancy-pypi-readme plugin, which comes from the
vendor bundle. `build.sh` installs the plugin into `$SRC_ROOT/backends` and puts that directory
on `PYTHONPATH` for this build alone.

The two recipes' `pypackages` are the same, and so is the bundle: both `sha256 =` lines name one
file's hash.
