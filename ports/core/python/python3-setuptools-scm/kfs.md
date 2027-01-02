## About

setuptools-scm sets a package's version from version control. matplotlib, astropy,
[python3-hatch-vcs](#port-python3-hatch-vcs) and others build with it.

## Notes

- **An archive from PyPI** carries `PKG-INFO`, and the version comes from there.
- **An archive of a tag from a forge** has neither that nor `.git`, and the build stops. Set
  `SETUPTOOLS_SCM_PRETEND_VERSION` in the port's `build.sh`.
