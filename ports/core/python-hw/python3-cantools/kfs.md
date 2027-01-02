## About
cantools turns raw frames from a CAN bus, the network inside vehicles and machines, into named signals. It
reads DBC, KCD, SYM, ARXML and CDD files, draws plots and writes C code.
[can-utils](#port-can-utils) records the frames.

## Notes
`--no-deps` means that pip installs only what `build.sh` names. When a release needs another module, add
it there as well as to the
[vendor bundle](../../../../docs/kdos/06-reference/glossary.md#vendor-bundle).

Two modules in the bundle, `packaging` and `typing_extensions`, are ports in `depends`. Do not install
them from it, or two packages own the same files.

Build isolation stays on. pip takes the build tools from the bundle.
