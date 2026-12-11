## About

libseccomp is a library for building seccomp filters. A seccomp filter is the kernel's
per-process list of allowed system calls, the requests a program makes to the kernel. The library
gives a plain C interface, so a program names the calls it allows instead of writing BPF, the
kernel's low-level filter language, by hand.

In KDOS its main consumer is the container stack behind every box. `crun`, the runtime podman
starts each container with, applies the seccomp profile of the container through it. `podman`,
`buildah`, `conmon` and `slirp4netns` are built with it as well; see
[The box](../../../../docs/kdos/03-architecture/packs-and-boxes.md#the-box).

Outside the boxes, `qemu` (`--enable-seccomp`) and `file` (`--enable-libseccomp`) sandbox
themselves with it, and `virtiofsd`, `swtpm`, `universal-ctags` and both WebKitGTK ports depend
on it too.

Apart from `--disable-static`, the port takes upstream's defaults. The Python bindings are off, as
they are unless `--enable-python` is given; they need Cython.

## Notes

`configure` stops with "please install gperf" when gperf is missing. gperf is a tool that
generates fast lookup tables as C code. The release archive already carries the generated
system-call lookup table, `src/syscalls.perf.c`. The Makefile runs gperf to rebuild that table
only when `syscalls.csv` or its template is newer, but the configure check is made regardless.

[gperf](#port-gperf) is in `depends` for that check. The library does not use it at run time.
