## About

v4l-utils is the user-space half of [Video4Linux]{.idx}: `libv4l2`, which converts a camera's
picture to a format the program reads, `libdvbv5` for television tuners, `v4l2-ctl` and
`ir-keytable`.

## Flags

- `-D_LARGEFILE64_SOURCE` — `v4l2-tracer` calls `open64` and `mmap64`, which musl otherwise hides.
- `-Dudevdir=/lib/udev` — where eudev reads rules.
- `-Dbpf=enabled` — `ir-keytable`'s decoders, which need clang and libbpf.
- `-Dgconv=disabled` — gconv is glibc's.
- `-Dqv4l2=disabled`, `-Dqvidcap=disabled` — the [qv4l2](#port-qv4l2) port builds them, after Qt.

## Notes

Change the libv4l switches here and in qv4l2 together.
