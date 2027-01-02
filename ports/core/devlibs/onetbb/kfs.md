## About

[oneTBB]{.idx} is a C++ library for running work on several processor cores. Blender, OpenCV,
OpenVDB, Embree and PrusaSlicer use it.

## Flags

- `-DTBB_STRICT=OFF` — Does not stop on a compiler warning.
- `-DTBBMALLOC_PROXY_BUILD=OFF` — The proxy replaces `malloc` through glibc's `__libc_free` and
  `__libc_realloc`, which musl does not export.

## Notes

`build.sh` stops when `libtbbbind_2_5.so` is missing. oneTBB builds that library, which places work
on NUMA nodes, only when pkg-config finds [hwloc](#port-hwloc) 2.5 or later, and it reports nothing
otherwise.
