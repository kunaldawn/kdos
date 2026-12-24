## About
The reference implementation of the Python [wheel]{.idx} format, the `.whl` archive a built
Python package is distributed in. The port is the `wheel` package and command. They unpack,
repack, retag and inspect `.whl` files, and convert eggs (an older Python package format) and
Windows installers to wheels.

It is a build dependency of many ports. [qemu](#port-qemu) is one: its `pythondeps.toml` lists
`wheel` in its `tooling` group of Python dependencies, beside `qemu.qmp`.

## Notes
The install runs with pip's build isolation on: pip builds the package in a temporary environment
that holds only the build requirements. wheel builds with flit_core
(`requires = ["flit_core >=3.11,<5"]`). The vendor bundle is the port's second source tarball,
which `build.sh` unpacks into `vendor`. pip installs flit_core into that temporary environment
from the bundle and not from the network (`--no-index --find-links=vendor`). flit_core needs
nothing else to build itself.

The bundle also carries `packaging`, wheel's one run-time dependency. Neither the build
environment nor the package takes it from the bundle: `--no-deps` leaves it out, and
[python3-packaging](#port-python3-packaging) in `depends` provides it. Nothing from the bundle is
installed into the package.
