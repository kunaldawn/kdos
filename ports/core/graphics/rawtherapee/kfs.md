## About

RawTherapee is a raw photo developer. A raw file holds the data a camera's sensor recorded,
before the camera has made a picture of it. RawTherapee turns that file into a finished image
through a long chain of demosaicing, exposure, colour, sharpening and lens-correction tools. It
does not change the raw file: it keeps the settings for each image in a `.pp3` processing profile
beside it.

The port builds two programs: `rawtherapee`, the GTK 3 interface, and `rawtherapee-cli`, which
applies profiles to files from a shell.

## Flags

- `-D WITH_SYSTEM_FMT=ON` — Uses the tree's [fmt](#port-fmt). Left at its default,
  `cmake/Dependencies.cmake` clones fmt from GitHub with `FetchContent`, CMake's download
  feature, at configure time, and the build has no network for that.
- `-D WITH_SYSTEM_LIBRAW=ON` — Uses the tree's [libraw](#port-libraw) instead of building the copy
  in the tarball.
- `-D WITH_SYSTEM_KLT=OFF` — Builds the KLT feature tracker in `rtengine/klt`, because KLT is not
  a port. This is upstream's default, written out so the recipe states it.
- `-D PROC_TARGET_NUMBER=0` — Adds no `-march` or `-mtune` of its own. Those compiler options aim
  the code at one processor model; without them the package runs on every x86-64 processor. This
  is upstream's default, written out.
- `-D CACHE_NAME_SUFFIX=""` — Gives the settings and cache directories no version suffix, so they
  live in `~/.config/RawTherapee` and `~/.cache/RawTherapee`. This is upstream's default, written
  out.
- `-D BUILD_BUNDLE=OFF` — Makes an ordinary install under the prefix, with absolute data paths,
  rather than a relocatable bundle.
- `-D BUILD_SHARED=OFF` — Upstream's default, written out. The option is declared in the
  top-level `CMakeLists.txt`, and nothing else in the Linux build reads it.
- `-D OPTION_OMP=ON` — Runs the processing on several threads through OpenMP. This is upstream's
  default, written out.
- `-D WITH_LTO=OFF`, `-D WITH_SIMDE=OFF`, `-D WARNINGS_AS_ERRORS=OFF`, `-D ENABLE_TCMALLOC=OFF` —
  Upstream's defaults, written out: no link-time optimisation, no SIMD Everywhere portability
  layer, warnings left as warnings, and the C library's allocator rather than tcmalloc.
- `-D WITH_JXL=ON` — Adds JPEG XL through [libjxl](#port-libjxl). Upstream's `AUTO` would
  leave it out when the library is missing. With `ON` passed by name, configure stops instead.
- `-D SVG_BACKEND=librsvg` — Draws the interface's SVG icons through
  [librsvg](#port-librsvg) rather than the alternative, lunasvg. This is upstream's default,
  written out.
- `-D USE_LIBCANBERRA=ON` — Plays a sound through [libcanberra](#port-libcanberra) when the
  batch queue finishes or a long edit completes. This is upstream's default on Linux, written
  out.

## Notes

RawTherapee keeps its interface languages as plain text files in
`/usr/share/rawtherapee/languages`. `kpkg`'s language rule, which removes translations from a
package, does not match that directory. The `find` after the install therefore removes all of the
files except `default`, the built-in English, the two English variants beside it, and the
directory's `LICENSE` and `README`.

Upstream's desktop entry claims `inode/directory`, so a folder could open in RawTherapee instead
of the file manager. `build.sh` replaces it with one without that type. The new entry keeps the
image and raw types and `StartupWMClass=rawtherapee`, the Wayland app_id GTK 3 takes from the
program's name. The hicolor PNG icons it names are upstream's.
