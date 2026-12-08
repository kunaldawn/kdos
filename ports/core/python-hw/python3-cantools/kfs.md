## About

cantools works with CAN bus traffic. CAN is the network that the controllers in a vehicle or a
machine use to talk to each other, and each message on it is called a frame. cantools reads CAN
bus database files (DBC, KCD, SYM, ARXML, CDD) and uses them to encode and decode CAN frames as
named signals.

On KDOS it is the step after [can-utils](#port-can-utils):

- `candump`, from can-utils, prints raw frames.
- `cantools decode` turns that output into signal names and values against a database.
- `cantools generate_c_source` writes the C a microcontroller decodes the same frames with.
- `cantools plot` draws signals over time with [matplotlib](#port-matplotlib).

## Notes

cantools needs several Python modules that nothing else in KDOS uses, so they have no ports of
their own. The recipe carries them in a
[vendor bundle](../../../../docs/kdos/06-reference/glossary.md#vendor-bundle),
`python3-cantools-vendor-<version>.tar.xz`. The bundle holds three groups of source
distributions (sdists, a Python package's source archive):

- The modules only cantools uses: `argparse-addons`, `bitstruct`, `crccheck`, `python-can` (with
  its own dependency `wrapt`) and `textparser`.
- The build requirements of those sdists: setuptools, `setuptools_scm` and `vcs_versioning`
  (which `setuptools_scm` depends on), with `packaging` and `flit_core`, the backend `packaging`
  builds with.
- `typing_extensions`, a dependency of `python-can`. It is there because `ports/fetch` resolves
  the runtime set from the package's own metadata (`pyrequirements = no`: not from a
  `requirements.txt`).

Neither `packaging` nor `typing_extensions` reaches the package from the bundle. `build.sh` does
not name them, and python-can imports both at run time from their ports in `depends`. See
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).

`pip3 install` names every distribution it installs and passes `--no-deps`, which tells pip not
to add dependencies by itself. The list in `build.sh` is therefore the whole closure: a module
the bundle holds but the list leaves out is not installed.

The build is not given `--no-build-isolation`. pip sets up each sdist's build requirements in a
temporary environment, and it takes them from the bundle alone (`--no-index --find-links=vendor`).
That is why setuptools and `setuptools_scm` are in the bundle although both are also ports.
