## About
[python-OBD]{.idx} (`obd`) is a Python library for a vehicle's OBD-II port, the diagnostic
socket. It reads live sensor data and diagnostic trouble codes, and clears the codes. It works
through an ELM327-type adapter on a serial port (a USB adapter appears as one); see
[The device groups and the udev rules](../../../../docs/kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules).

Numeric sensor values are returned as pint quantities carrying their unit, so `import obd`
imports pint.

## Notes
pint and its two helpers, flexcache and flexparser, have no other consumer in the tree, so they
have no ports. They are the `pypackages` of the
[vendor bundle](../../../../docs/kdos/06-reference/glossary.md#vendor-bundle),
with pint pinned there to a release within the `pint==0.24.*` that obd declares. `build.sh`
installs them by name into this package with `--no-deps`, so pip adds no dependencies by itself.

The build runs with `--no-build-isolation`, which makes pip build against the installed ports
and not in a temporary environment. That works because everything the three need is a port in
`depends`:

- their own runtime dependencies, platformdirs and typing-extensions;
- their build requirements, setuptools and setuptools-scm (setuptools also builds obd).

The three also name `wheel` as a build requirement, which this setuptools does not need: it
builds the wheel itself. The bundle carries sdists (source archives) of setuptools,
setuptools_scm, wheel and their own requirements, which `ports/fetch` collects as the build
requirements. With build isolation off, pip uses none of them.

The bundle is unpacked into `$SRC_ROOT/vendor`, beside the source tree and not inside it. obd
keeps its package at the top of the tree and lists no packages, so setuptools discovers them by
itself. It would take a `vendor` directory there for a second top-level package and refuse to
build; see [Where the bundle goes](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes).
