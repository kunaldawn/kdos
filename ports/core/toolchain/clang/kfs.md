## About
[Clang]{.idx} is LLVM's C, C++ and Objective-C compiler. The package comes with clang's own
tools, among them `clang-format` and the static analyzer's `scan-build`, and with those of
`clang-tools-extra`, among them the language server `clangd` and `clang-tidy`. It also installs
`libclang`, the C interface to clang's parser, and `libclang-cpp.so`, the C++ libraries as one
shared object.

The system C and C++ compiler stays GCC. Nothing in the environment makes clang the default, and
a port uses clang only when its recipe asks for it. Among the ports that do are:

- the browsers ([chromium](#port-chromium), [firefox-esr](#port-firefox-esr),
  [librewolf](#port-librewolf)) and [thunderbird](#port-thunderbird);
- the BPF tools ([bpftrace](#port-bpftrace), [bcc](#port-bcc), [bpftool](#port-bpftool));
- [mesa](#port-mesa).

The OpenCL driver of [mesa-opencl](#port-mesa-opencl), rusticl, compiles OpenCL C with clang's
libraries. Everything that runs [bindgen](#port-bindgen) loads `libclang` at build time.

The build is standalone, which means it builds clang alone and nothing of LLVM itself. It
configures the `clang` directory of the `llvm-project` archive against the installed
[llvm](#port-llvm), which it finds through `/usr/lib/cmake/llvm`.

## Flags
- `CMAKE_C_FLAGS_RELEASE` — Replaces CMake's Release flags, `-O3 -DNDEBUG`, with the tree's
  `CFLAGS` and `-DNDEBUG`.
- `CMAKE_CXX_FLAGS_RELEASE` — The same for C++.
- `LLVM_ENABLE_RTTI=ON` — Builds clang with C++ run-time type information, the data that lets a
  running program ask what type an object is. This matches the llvm port.
- `LLVM_ENABLE_EH=ON` — Asks for C++ exception support, but does not get it. In this standalone
  build the installed `LLVMConfig.cmake` sets `LLVM_ENABLE_EH` to the value the llvm port was
  built with, which does not enable it, and that value takes the place of the command line's.
  clang is compiled with `-fno-exceptions`, and the installed `libclang-cpp.so` has no
  `.gcc_except_table` section.
- `CLANG_ENABLE_LIBXML2=ON` — Lets clang use libxml2, an XML library. It reaches only
  `c-index-test`, which checks libclang's comment XML against its schema.
- `CMAKE_REQUIRE_FIND_PACKAGE_LibXml2=ON` — Makes a missing libxml2 a configure error. clang
  looks for libxml2 with a `QUIET` `find_package`, so without this switch a missing libxml2 gives
  a `c-index-test` built without it.
- `CLANG_BUILD_EXAMPLES=OFF` — Builds none of clang's example plugins.
- `CLANG_INCLUDE_DOCS=ON` — Generates the documentation targets. It defaults to
  `LLVM_INCLUDE_DOCS`, which a standalone build never defines. Without the switch
  `docs-clang-man` does not exist and the build after the install stops.
- `CLANG_TOOLS_EXTRA_INCLUDE_DOCS=ON` — The same for `clang-tools-extra`, whose target is
  `docs-clang-tools-man`.
- `LLVM_ENABLE_SPHINX=ON` — Makes the Sphinx targets available. Sphinx is the documentation
  generator the manual pages are built with, and [python3-sphinx](#port-python3-sphinx) is in
  `depends` for it.
- `SPHINX_OUTPUT_HTML=OFF` — Creates no HTML documentation targets.
- `SPHINX_OUTPUT_MAN=ON` — Creates the manual-page targets.
- `SPHINX_WARNINGS_AS_ERRORS=OFF` — Keeps a Sphinx warning in the release's own documents from
  failing the manual-page build.
- `CLANG_INCLUDE_TESTS=OFF` — Generates no test targets. With `LLVM_INCLUDE_TESTS=OFF`, no tests
  are configured at all.
- `LIBCLANG_BUILD_STATIC=ON` — Builds `libclang.a` beside `libclang.so`, for a consumer that
  links libclang statically.
- `CLANG_LINK_CLANG_DYLIB=OFF` — Links the clang tools against clang's component libraries
  rather than `libclang-cpp.so`, as the llvm port links its tools against its components.
  `libclang-cpp.so` is built and installed either way.
- `CLANG_BUILT_STANDALONE=ON` — Names a setting clang makes itself when its directory is the top
  of the CMake tree, as `-S clang` makes it. Naming it changes nothing.
- `CLANG_ENABLE_CLANGD=ON` — Builds `clangd`, the language server editors talk to.
- `CLANGD_BUILD_XPC=OFF` — Builds no XPC transport for clangd. XPC is macOS's inter-process
  mechanism, and the default is already off on Linux.
- `LLVM_EXTERNAL_CLANG_TOOLS_EXTRA_SOURCE_DIR` — Says where `clang-tools-extra` is. A standalone
  clang build reaches clangd, clang-tidy and the other extra tools only through this variable.
  Without it the same build produces a compiler and none of them, and reports success.
- `LLVM_TARGETS_TO_BUILD` — Names five targets, the kinds of machine to generate code for, but
  has no effect. In this standalone build the installed `LLVMConfig.cmake` sets
  `LLVM_TARGETS_TO_BUILD` to the list llvm was built with, every target, and that takes the
  place of the command line's. The installed `clang` links the code generators of every target
  LLVM has, and the target-specific headers such as `arm_neon.h` and `riscv_vector.h` are
  installed in the resource directory.

## Notes
The manual pages are built by target after the install and copied by hand. Nothing puts them in
the default build without `LLVM_BUILD_DOCS`, and that would bring in every other documentation
target too. `docs-clang-man` makes `clang(1)` and `diagtool(1)`. `docs-clang-tools-man` makes
`extraclangtools(1)`, the `clang-tools-extra` manual as one page.

`CLANG_DEFAULT_OPENMP_RUNTIME` is left at its default, `libomp`, which [openmp](#port-openmp)
installs. `clang -fopenmp` therefore compiles against its `omp.h` and links `libomp`. The
default matters because the driver passes `-fopenmp` on to the front end only for `libomp` and
`libiomp5`. Pointed at GCC's `libgomp`, a program would link, but every OpenMP pragma would be
dropped and it would run serially with no diagnostic.

The helper scripts of the static analyzer and of `intercept-build` (`ccc-analyzer`,
`c++-analyzer`, `analyze-cc`, `intercept-cc` and the rest) are installed in CMake's default
`/usr/libexec`, and must stay there. `scan-build` looks for `ccc-analyzer` and `c++-analyzer`
only in `../libexec` beside its own directory and in that directory itself, and `analyze-build`
looks for `analyze-cc` only in `../libexec`. Installed anywhere else, `scan-build` stops with
`'ccc-analyzer' does not exist at '/usr/bin/ccc-analyzer'`.

The LLVM options named here that `LLVMConfig.cmake` also sets (`LLVM_ENABLE_RTTI`,
`LLVM_ENABLE_EH`, `LLVM_TARGETS_TO_BUILD`) follow the llvm port, whatever this command line
says. A change to one of them belongs in the llvm recipe.
