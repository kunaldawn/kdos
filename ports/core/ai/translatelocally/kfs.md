## About

translateLocally is a Qt 6 program that translates text between languages. It does the work on
the CPU, with neural models from the Bergamot project, so the text never leaves the machine. The
package carries no models: the program downloads a language pair's model on request (on the
command line, `--download-model`).

Several libraries sit under the program, all compiled into it:

- bergamot-translator;
- the Marian inference engine (`marian-dev`, the Bergamot fork), which runs the models;
- intgemm, for 8- and 16-bit integer matrix multiplication;
- a fork of SentencePiece, for tokenising (cutting text into the pieces a model reads);
- ssplit-cpp, for splitting sentences.

## Flags

- `-DBUILD_ARCH=x86-64` — The `-march=` value translateLocally and Marian put on every compile
  line; it tells the compiler which processor to build for. Upstream's default is `native`, which
  compiles for the build machine's processor, and on that value Marian also probes the machine
  and adds `-mavx2`, `-mavx512f` and the rest. On any other value Marian adds `-msse4.1` on
  x86-64 instead, so the program needs a processor with SSE4.1. intgemm reads CPUID, the
  processor's report of its own features, when it runs and picks its SSE2, SSSE3, AVX2, AVX-512BW
  or AVX-512 VNNI kernels then.
- `-DMARIAN_GIT_REVISION="${_marian:0:7}"` — The Marian revision compiled into its version
  string, here the first seven characters of the pinned commit. The option exists only with
  `marian-no-git.patch`.
- `-DCOMPILE_CUDA=OFF` — No GPU build; CUDA is not a port.
- `-DUSE_MKL=OFF` — Do not look for Intel MKL, which is not a port. Marian's default is to look
  for it first. Off, it takes the OpenBLAS branch: `BLAS_VENDOR` is `OpenBLAS` and it looks for a
  CBLAS, the C interface to the BLAS linear-algebra routines, in [openblas](#port-openblas).
- `-DUSE_STATIC_LIBS=OFF` — Link the program's libraries shared, found the way CMake finds them
  by default. translateLocally and bergamot-translator set this `ON`, which makes Marian link
  libgcc and libstdc++ statically and search for `.a` files (static libraries) only.
- `-DUSE_DOXYGEN=OFF`, `-DUSE_CCACHE=OFF` — No API documentation from Doxygen (on by default in
  Marian) and no compiler cache.
- `-DCOMPILE_SERVER=OFF`, `-DCOMPILE_PYTHON=OFF`, `-DCOMPILE_TESTS=OFF` — Build neither
  `marian-server`, nor bergamot-translator's Python bindings, nor its tests. All three are off
  upstream. The recipe names them so that a change of default cannot add them.
- `-DBUILD_EXTERNAL_LIBARCHIVE=OFF` — Link the system [libarchive](#port-libarchive), which
  unpacks downloaded models, instead of building a copy as a CMake external project. This is
  upstream's default, named so it cannot change.
- `-DSSPLIT_USE_INTERNAL_PCRE2=OFF` — ssplit-cpp links the system [pcre2](#port-pcre2) rather
  than building its own. Also ssplit-cpp's default, named so it cannot change.
- `-DSSPLIT_PREFER_STATIC_COMPILE=OFF` — Do not ask CMake to prefer static libraries. Upstream's
  default is `ON`, which puts `.a` ahead of `.so` in CMake's library search. The tree installs no
  static PCRE2, so the search finds the shared library either way; off, it is not asked to prefer
  one that is not there.

## Patches

All six patch the vendored Marian under `3rd_party/bergamot-translator/3rd_party/marian-dev/`.

- `marian-musl-no-execinfo.patch` — In `src/3rd_party/ExceptionWithCallStack.cpp`, includes `<execinfo.h>` and walks the stack with `backtrace()` only when `__GLIBC__` is defined, that is, only on the glibc C library. musl, the C library KDOS uses, has neither the header nor the function, so on musl the call-stack dump prints one line saying the C library has no `backtrace()`.
- `marian-musl-strerror-r.patch` — In `src/3rd_party/zstr/strict_fstream.hpp`, takes the XSI `strerror_r()` branch (it returns an `int`) whenever the C library is not glibc. `strerror_r()` turns an error number into a message and exists in two forms. The source picks the GNU branch, which expects a `char *` back, whenever `_GNU_SOURCE` is defined, and musl's `strerror_r` is XSI only.
- `marian-cstdint.patch` — Adds `#include <cstdint>` to `src/3rd_party/faiss/utils/misc.h` and `src/microsoft/quicksand.h`, which use the fixed-width integer types without including the header that declares them.
- `no-werror.patch` — Removes `-Werror` from Marian's `ALL_WARNINGS` list and from intgemm's compile options. `-Werror` makes the compiler treat every warning as an error, so without the patch a warning the tree's compiler raises stops the build.
- `marian-honour-flags.patch` — Marian sets `CMAKE_CXX_FLAGS` and `CMAKE_C_FLAGS` outright, which drops the exported `CXXFLAGS` and `CFLAGS`. The patch starts each from its existing value, so the tree's flags reach every compile line, with Marian's own after them.
- `marian-no-git.patch` — Replaces the custom command in `src/CMakeLists.txt` that writes `common/git_revision.h` by running `git log` (and depends on `.git/logs/HEAD`) with a cache variable, `MARIAN_GIT_REVISION`, written into that header with `file(CONFIGURE)`. A source archive has no `.git`, so the command's dependency on `.git/logs/HEAD` cannot be met and `git log` has no repository to read.

## Notes

Upstream keeps these libraries as git submodules, which are other repositories pinned inside a
repository at one commit. GitHub's archive of a commit does not carry its git submodules. The recipe
therefore fetches each of the five the build compiles as its own source, pinned by the commit in
its helper (`_bergamot`, `_marian`, `_intgemm`, `_spm`, `_ssplit`). `build.sh` copies each into
the directory the submodule occupies before any patch is applied. The other submodules stay
empty, because this x86-64 configuration compiles none of them.

Bumping translateLocally means reading the submodule commits of the new revision and moving
every helper with it. A submodule left behind builds a mismatched engine.

After the configure, `build.sh` fails the build unless `CMakeCache.txt` records
`cblas_openblas_WORKS:INTERNAL=1`. The check is there because Marian's BLAS search does not stop
the configure when it finds no working CBLAS; it only leaves `BLAS_FOUND` undefined.

Upstream installs its logo as `/usr/share/icons/translateLocally_logo.png` and `.svg`, and its
desktop entry names `Icon=translateLocally_logo`. Neither file is in hicolor's `apps/` directory,
where the desktop looks for an application's icon (see
[desktop entries](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)).
`build.sh` therefore deletes all three files. It then rasterises the SVG with `rsvg-convert` to
48, 128 and 256 pixel PNGs under `hicolor/<size>/apps/translateLocally.png`, and writes an entry
that names that icon.
