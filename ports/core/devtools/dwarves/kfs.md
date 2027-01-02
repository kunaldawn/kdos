## About
dwarves is [pahole]{.idx} and its companions, which read debug information. The [linux](#port-linux)
build runs `pahole` to write BTF, the type data that [bpftrace](#port-bpftrace) reads.

## Flags
- `-DLIBBPF_EMBEDDED=OFF` — The [libbpf](#port-libbpf) port.
- `-DLIB_INSTALL_DIR=lib` — `CMAKE_INSTALL_LIBDIR` does not reach these libraries.
- `-DCMAKE_DISABLE_FIND_PACKAGE_Python3=ON` — No `ostra-cg`, which would follow whether python3 is installed.

## Notes
Configure passes without [argp-standalone](#port-argp-standalone) and
[musl-obstack](#port-musl-obstack), and says `Assuming argp is in libc`. The compile then fails.
