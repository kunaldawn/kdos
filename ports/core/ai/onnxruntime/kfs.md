## About
[ONNX Runtime]{.idx} runs neural-network models saved in the ONNX format. The port builds the C and
C++ library and the Python module, which [piper](#port-piper) uses for its voices. Models run on
the CPU only.

## Flags
- `-Wa,--noexecstack` — with the linker's `-z noexecstack`, keeps the hand-written assembly from
  asking for an executable stack, which the package lint refuses.
- `-DFETCHCONTENT_TRY_FIND_PACKAGE_MODE=NEVER` — build every dependency from its pinned source; a
  system protobuf would put two versions of abseil in one process.
- `-Donnxruntime_CMAKE_DEPS_MIRROR_DIR` — take the dependencies' archives from the `ort-*` sources,
  which `build.sh` links under their URLs.
- `-Donnxruntime_BUILD_SHARED_LIB=ON`, `-Donnxruntime_ENABLE_PYTHON=ON` — build the shared library
  and the Python module, both off upstream.
- `-Donnxruntime_BUILD_UNIT_TESTS=OFF` — skip the tests, which need googletest, not among the
  sources.

## Patches
- `gcc16-cstdint.patch` — adds the missing `#include <cstdint>` to `tensor_shape.h`.

## Notes
On a version bump, take every dependency again from `cmake/deps.txt`: the build checks each file
against the SHA-1 there. A source's file name must begin with `ort-`, or the mirror loop skips it
and the build tries the network.

[patch](#port-patch) is in `depends` because CMake applies upstream's own patches to several
dependencies.

The Python wheel carries its own copies of the two shared libraries. `build.sh` replaces them with
links to the ones in `/usr/lib`.
