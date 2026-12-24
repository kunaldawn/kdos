## About
[SCons]{.idx} is a build tool written in Python. A project that uses it describes how it is
built in an `SConstruct` file, which is a Python script. KDOS carries SCons because
[gpsd](#port-gpsd) has no other build system; [goxel](#port-goxel) builds with it too.

## Notes
The install runs with pip's build isolation on, which is unusual among the tree's Python ports.
Build isolation means pip, Python's package installer, builds a package in a temporary
environment of its own that holds only the tools the package asks for.

The vendor bundle, a second archive the recipe lists beside the source, holds one distribution,
the setuptools sdist (a package in source form). `build.sh` unpacks it into `vendor`, and pip
builds setuptools from there into its temporary build environment
(`--no-index --find-links=vendor`) before it builds SCons. Nothing from the bundle is installed
into the package.

The three manual pages, `scons.1`, `scons-time.1` and `sconsign.1`, are already rendered at
the top of the source distribution. pip does not install them, so `build.sh` copies them as they
are.
