## About
This is Clang, LLVM's C, C++ and Objective-C compiler, of the 21 series. It is installed under
`/usr/lib/llvm21` beside [llvm21](#port-llvm21), and it is there for [zig](#port-zig). Each of
the two is a [slot](../../../../docs/kfs/17-appendices/glossary.md#slot): a port that installs a
second version of some software beside the tree's main one. Zig compiles C and C++ with
clang's libraries and links `libclang-cpp.so` of the same series, so the slot needs a clang as
well as an LLVM.

Nothing under the prefix is on `PATH`, so `clang` on the command line is still the system
[clang](#port-clang). How the slot is kept apart from the system copy is in
[A second version beside the first](../../../../docs/kdos/05-developer/writing-ports.md#a-second-version-beside-the-first).

The 21 series is published as one tarball per component. This port carries clang's and the
shared `cmake` tarball, and builds standalone against llvm21's CMake package.

## Flags
- `CMAKE_INSTALL_PREFIX=$_prefix` — Installs everything under `/usr/lib/llvm21`.
- `CMAKE_C_FLAGS_RELEASE` — Replaces CMake's Release flags, `-O3 -DNDEBUG`, with the tree's
  `CFLAGS` and `-DNDEBUG`.
- `CMAKE_CXX_FLAGS_RELEASE` — The same for C++.
- `LLVM_DIR=$_prefix/lib/cmake/llvm` — Names the LLVM CMake package to build against. It is the
  slot's, not the system's in `/usr/lib/cmake/llvm`, which a plain search would find first.
- `LLVM_ENABLE_RTTI=ON` — Builds clang with C++ run-time type information, the data that lets a
  running program ask what type an object is. This matches llvm21.
- `CLANG_ENABLE_LIBXML2=ON` — Lets clang use libxml2, an XML library. It reaches only
  `c-index-test`'s check of libclang's comment XML against its schema.
- `CMAKE_REQUIRE_FIND_PACKAGE_LibXml2=ON` — Makes a missing libxml2 a configure error. clang
  looks for libxml2 with a `QUIET` `find_package`, so without this switch a missing one gives a
  `c-index-test` built without it.
- `CLANG_BUILD_EXAMPLES=OFF` — Builds no example plugins.
- `CLANG_INCLUDE_DOCS=OFF` — Creates no documentation targets, so no manual page is generated.
  The one page under the prefix is `scan-build.1`, which the static analyzer installs as a plain
  file.
- `CLANG_INCLUDE_TESTS=OFF` — Creates no test targets. With `LLVM_INCLUDE_TESTS=OFF`, there are
  no tests at all.
- `CLANG_LINK_CLANG_DYLIB=OFF` — Links the clang tools against clang's component libraries, not
  `libclang-cpp.so`, which is built and installed all the same.
- `BUILD_SHARED_LIBS=ON` — Builds each clang component as its own shared library, as llvm21
  builds LLVM's. This port installs no static archives. Its programs and libraries find each
  other through their `$ORIGIN/../lib` run path, a library search path recorded in each file.
- `CLANG_BUILT_STANDALONE=ON` — Names a setting clang makes itself when its directory is the top
  of the CMake tree, as it is here. Naming it changes nothing.

## Notes
`clang-tools-extra` is not built here, so the slot has no `clangd` or `clang-tidy`. Those are
the system clang's.

The `mv` line gives the unpacked `cmake-<version>.src` the name `cmake`, beside clang's own
directory. clang's `CMakeLists.txt` reads the shared CMake modules from `../cmake`, so that is
where it has to be.
