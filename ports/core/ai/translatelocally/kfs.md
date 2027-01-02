## About

translateLocally translates text on the CPU with the Bergamot project's models, so the text never
leaves the machine. The package carries no models: the program downloads a language pair on
request.

## Flags

- `-DBUILD_ARCH=x86-64` — build for any x86-64 processor with SSE4.1; the default, `native`, ties the
  program to the build machine.
- `-DMARIAN_GIT_REVISION` — the Marian version string, an option `marian-no-git.patch` adds.
- `-DUSE_MKL=OFF` — use [openblas](#port-openblas) instead of looking for Intel MKL first.
- `-DUSE_STATIC_LIBS=OFF`, `-DSSPLIT_PREFER_STATIC_COMPILE=OFF` — link shared libraries; upstream
  searches for static ones.

## Patches

- `marian-musl-no-execinfo.patch` — uses `backtrace()` only on glibc.
- `marian-musl-strerror-r.patch` — takes the XSI `strerror_r()` on musl.
- `marian-cstdint.patch` — adds the missing `#include <cstdint>` to two files.
- `no-werror.patch` — removes `-Werror` from Marian and intgemm.
- `marian-honour-flags.patch` — keeps the tree's `CFLAGS` and `CXXFLAGS`, which Marian overwrites.
- `marian-no-git.patch` — takes Marian's revision from a CMake variable instead of `git log`.

## Notes

GitHub's archive lacks the submodules, so each is a source of its own, pinned by a helper such as
`_marian`. On a version bump, read the new revision's submodule commits and move every helper, or the
engine does not match the program.

Marian does not stop when it finds no working CBLAS, so `build.sh` checks `CMakeCache.txt` for
OpenBLAS.

Upstream's icons are not in hicolor's `apps/`, where the desktop looks, so `build.sh` writes its own
icons and desktop entry.
