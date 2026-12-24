## About

Automat is a Python library for writing finite-state machines: models of something that is
always in one of a fixed set of states. You declare the states, inputs and outputs on a class,
and the transitions between them are checked when the class is defined.
[python3-twisted](#port-python3-twisted) builds the state machine of its reconnecting
`ClientService` with it.

## Notes

Automat builds with setuptools. It takes its version through
[python3-setuptools-scm](#port-python3-setuptools-scm), which reads the `PKG-INFO` in the release
archive.

Its `pyproject.toml` also lists hatch-vcs and wheel among the build requirements, yet neither is
in `depends`. The setuptools backend imports neither of them, and the install runs with
`--no-build-isolation`, so pip builds with the tools already installed.

On the Python versions the tree has, Automat imports nothing outside the standard library.
