## About
[oneTBB]{.idx} (oneAPI Threading Building Blocks) is a C++ library that programs use to spread
work over several processor cores. A program hands it tasks, and the library runs them in
parallel. It provides parallel loops and reductions, flow graphs, concurrent containers, and a
scalable memory allocator.

Blender, OpenCV, OpenImageIO, OpenVDB, Embree, PrusaSlicer and the other ports that name it in
`depends` run their parallel work on it.

## Flags
- `-DTBB_TEST=OFF`, `-DTBB_EXAMPLES=OFF`, `-DTBB4PY_BUILD=OFF` — Build no tests, no examples and
  no `tbb4py` Python module.
- `-DTBB_STRICT=OFF` — Do not treat compiler warnings as errors, which upstream does by default.
  With it on, a warning that a newer compiler adds would stop the build.
- `-DTBBMALLOC_BUILD=ON`, `-DTBBMALLOC_PROXY_BUILD=OFF` — Build `libtbbmalloc`, the scalable
  allocator that programs call explicitly. Do not build `libtbbmalloc_proxy`, which replaces
  `malloc` and `free` in every process that loads it. The proxy looks up glibc's internal entry
  points `__libc_free` and `__libc_realloc` with `dlsym`. KDOS's C library is musl, and musl's
  `libc.so` exports neither.
- `-DTBB_DISABLE_HWLOC_AUTOMATIC_SEARCH=OFF` — Let CMake find [hwloc](#port-hwloc), the library
  that reports a machine's processor and memory layout, through pkg-config, and build `tbbbind`
  against it. `tbbbind` is the library that pins task arenas to NUMA nodes (groups of processors
  that each have their own memory) and core types. Upstream's default turns the search off
  whenever CMake considers the build a cross build; the switch states the native default.

## Notes
The last line of `build.sh` requires `libtbbbind_2_5.so` to be in the package. The check works
because of how oneTBB names `tbbbind`. The name follows the hwloc that pkg-config found:
`tbbbind_2_5` for hwloc 2.5 or later and `tbbbind_2_0` below. When pkg-config finds no hwloc,
oneTBB builds no `tbbbind` at all.

A configure that missed hwloc therefore stops the build instead of installing a oneTBB without
NUMA placement. An hwloc older than 2.5 stops it too.
