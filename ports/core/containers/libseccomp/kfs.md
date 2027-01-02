## About
libseccomp builds the filters that limit which system calls a program may make. `crun` filters every
[box](../../../../docs/kdos/03-architecture/packs-and-boxes.md#the-box) with it, and podman, qemu,
file and both WebKitGTK ports use it.

## Notes
`configure` stops with "please install gperf" without [gperf](#port-gperf), although the release
already holds the table gperf would write.
