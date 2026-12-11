## About

constantly gives Python symbolic constants, which are fixed values a program refers to by name.
It offers three kinds: named constants, constants with values, and bit flags. Each kind is
grouped in a container class.

In KDOS, [python3-twisted](#port-python3-twisted) uses them for its log levels and protocol
constants.

## Notes

`setup.py` imports `versioneer` to read the version, so
[python3-versioneer](#port-python3-versioneer) is in `depends`.

The release archive carries a generated `constantly/_version.py` that holds the version. Because
of that file, versioneer needs no git metadata and no directory name to find it.
