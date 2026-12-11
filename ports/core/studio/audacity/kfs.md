## About

Audacity is a multitrack audio editor and recorder. It records, edits and mixes tracks, and runs
its built-in effects, LV2 plugins and Nyquist effects.

This port is Audacity 4. Its interface is rewritten in Qt 6 and QML on "muse", the framework
MuseScore Studio also uses. Under the interface are the audio engine and libraries of Audacity 3,
which the source tree keeps in `au3/`. The tree carries Audacity 3's LADSPA host, but no build
file compiles it. FFmpeg import and export loads the libraries of the [ffmpeg](#port-ffmpeg) port
at run time.

## Flags

- `-D EXTDEPS_CACHE="$SRC/offline-deps"` — where Audacity's dependency engine, `muse_deps`, keeps
  its cache. The engine resolves each third-party library by downloading a source or a prebuilt
  archive into that cache. The release tarball carries every source the engine can fetch under
  `offline-deps/downloads`, so pointing the cache there means nothing is downloaded. `build.sh`
  exports the same value as an environment variable as well: the configure step reads the `-D`
  form, and the engine's per-dependency builds read the environment variable.
- `-D EXTDEPS_OVERRIDE_ALL=SYSTEM` — take from its KDOS port every library dependency the engine
  would otherwise fetch prebuilt or rebuild. These are expat, the Ogg, Vorbis, FLAC, Opus, LAME,
  mpg123, WavPack and libsndfile codecs, PortAudio, libpng, zlib, FreeType, HarfBuzz, pugixml,
  wxWidgets' base library, [libid3tag](#port-libid3tag), [twolame](#port-twolame),
  [soxr](#port-soxr), [sqlite](#port-sqlite), [soundtouch](#port-soundtouch),
  [libsbsms](#port-libsbsms), the LV2 host stack ([lv2](#port-lv2), [lilv](#port-lilv),
  [suil](#port-suil) and [zix](#port-zix)) and [rapidjson](#port-rapidjson), each in `depends`.
  rapidjson is header-only, meaning it is header files alone with nothing to link. The engine has
  no system path for the remaining sources, so they are compiled into the program from the
  tarball's copies: Nyquist, pffft, the loop-tempo-estimator and tft libraries, and the
  header-only picojson.
- `-D libid3tag_LIB_libid3tag=/usr/lib/libid3tag.so` — names the libid3tag library for the engine.
  Its system lookup searches for a library called `libid3tag`, which CMake turns into
  `liblibid3tag.so`, so on its own it finds nothing and stops the configure step. With the
  variable set the engine takes the [libid3tag](#port-libid3tag) port's library as found.
- `-D EXTDEPS_OVERRIDE_UTFCPP=REBUILD` — a per-dependency override, which wins over the `_ALL` one.
  utf8cpp is header-only and is rebuilt from the tarball's copy. Under `SYSTEM` the engine would
  swap it for the CMake package of the [utfcpp](#port-utfcpp) port.
- `-D EXTDEPS_OVERRIDE_VST3SDK=REBUILD` — the same override for the VST3 SDK, which the framework
  always compiles. Under `SYSTEM` the engine looks for an installed SDK under `/usr/src/vst3sdk`
  or `/usr/share/vst3sdk`, which no port provides, and stops the configure step.
- `-D CMAKE_SKIP_INSTALL_RPATH=ON` — install every binary with no `RPATH`, a list of library
  directories recorded inside a binary. The bundled KDDockWidgets sets
  `CMAKE_INSTALL_RPATH_USE_LINK_PATH`, which writes the link directories into the installed
  files. Audacity's libraries are in `/usr/lib`, where the loader looks anyway (see
  [what the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)).
- `-D AU4_BUILD_CONFIGURATION=app` — build the desktop application, rather than the portable
  Windows build and the unit-test configuration.
- `-D AU4_BUILD_MODE=release` — build a stable release. Upstream's default is `dev`, which marks
  the program unstable and names it `Audacity4Development`.
- `-D MUSE_ENABLE_UNIT_TESTS=OFF` — build none of the framework's or the modules' unit tests,
  which default to on.
- `-D MUSE_COMPILE_USE_CCACHE=OFF` — call the tree's compiler directly. Upstream's default puts
  any `ccache` it finds in front of the compiler.
- `-D MUSE_MODULE_UPDATE=OFF` — build no update checker. Upstream's stub module, a placeholder,
  takes its place.
- `-D MUSE_MODULE_DIAGNOSTICS_CRASHPAD_CLIENT=OFF` — build no Crashpad crash-reporting client. It
  is off by default upstream, which turns it on for its own CI builds.
- `-D AU_BUILD_CLOUD_AUDIOCOM=OFF` — leave out the audio.com cloud module.
  `-D AU_BUILD_USAGEINFO_MODULE=OFF` leaves out the usage-information module. Both are on by
  default upstream.
- `-D AU_USE_LIBCURL=OFF` — build the network manager without libcurl, which is not in `depends`.
  This is upstream's default.
- `-D AU_MODULE_EFFECTS_VST=OFF` — build no VST3 effect hosting. Upstream's VST stub module is
  built in its place (see `vst-stub-include.patch`).
- `-D AU_MODULE_EFFECTS_LV2=ON` — and `-D AU_MODULE_EFFECTS_NYQUIST=ON`: LV2 plugin hosting and
  the Nyquist effects, both compiled from the tarball's copies.
- `-D AU_USE_SBSMS=ON` — and `-D AU_USE_SOUNDTOUCH=ON`: the SBSMS time-stretching and SoundTouch
  pitch-and-tempo effects.
- `-D AU_USE_PORTMIXER=ON` — build the in-tree PortMixer, which reads and sets the input and
  output volume of the selected audio device.
- `-D AU_RUN_LRELEASE=OFF` — compile no interface translations. The
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)
  keeps the package English only, and `build.sh` also deletes every `.qm` catalogue the install
  puts under a `locale` directory.
- `-D_LARGEFILE64_SOURCE` — a macro that `build.sh` adds to `CXXFLAGS`. musl, the C library KDOS
  is built on, declares the 64-bit file-offset names (`stat64`, `off64_t`, `lseek64`) only under
  this macro, which `_GNU_SOURCE` does not imply (see
  [a glibc-only call on musl](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-glibc-only-call-on-musl)).

## Patches

- `sqlite-helpers-cstdint.patch` — Adds `#include <cstdint>` to `au3/libraries/au3-sqlite-helpers/sqlite/Statement.h`, which names `int64_t` without including the header that defines it. The tree's GCC C++ library headers do not bring `<cstdint>` in on the way to their own (see [a standard header the source never includes](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-standard-header-the-source-never-includes)).
- `beats-formatter-pow10.patch` — Renames the file-local `pow10()` in `src/uicomponents/components/internal/numeric/beatsformatter.cpp` to `powerOf10()`. musl's `<math.h>` declares the GNU extension `double pow10(double)` under `_GNU_SOURCE`, which g++ always defines. Every call with a `size_t` argument is then ambiguous between the two functions (see [a project function named like a C library extension](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-project-function-named-like-a-c-library-extension)).
- `vst-stub-include.patch` — Makes `src/stubs/vst/vsteffectsstubmodule.cpp` include the stub's own header, `vsteffectsstubmodule.h`, instead of the real module's `vsteffectsmodule.h`. With `AU_MODULE_EFFECTS_VST=OFF` the stub is compiled, and the real module's header is not on its include path. The stub's header declares the same class (see [a stub that includes the real module's header](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-stub-that-includes-the-real-modules-header)).
- `wayland-platform.patch` — Removes the block of `src/app/main.cpp` that, on Linux, sets `QT_QPA_PLATFORMTHEME=gtk3` (unless `AU_QT_QPA_PLATFORM` is `offscreen`) and, unless `AU_QT_QPA_PLATFORM` is set, `QT_QPA_PLATFORM=xcb`. Unpatched, Audacity is always an Xwayland window with the GTK 3 platform theme. Patched, Qt follows the session's `QT_QPA_PLATFORM` and `QT_QPA_PLATFORMTHEME` (see [a graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)), so the window is a native Wayland one in the desktop's colours.
- `muse-extensions-qml-no-unity.patch` — Sets `UNITY_BUILD OFF` on one target, `muse_extensions_qml`, the QML module of the framework's extensions, in `muse/framework/extensions/qml/Muse/Extensions/CMakeLists.txt`. `MUSE_COMPILE_USE_UNITY` is on by default and merges a module's sources, twelve at a time, into one translation unit. This module's sources do not compile merged, and with the patch each compiles on its own. No other target's unity setting changes.

## Notes

The dependency engine applies its own patches to the dependency sources with `git apply`, so
[git](#port-git) is a build dependency.

`build.sh` writes its own desktop entry, `org.audacityteam.Audacity.desktop`, the file that puts
Audacity in the application menu. Audacity sets its desktop file name to
`org.audacityteam.Audacity.desktop`, so its Wayland app id is `org.audacityteam.Audacity`, which
the entry repeats in `StartupWMClass`. The entry claims only `application/x-audacity`, Audacity's
own project type, and leaves audio files to the music player.

On a machine with no capture device, Audacity shows "Error opening recording device ... Invalid
sample rate" whenever a project opens. It starts input monitoring through PortAudio, and no switch
or system default turns that off (see
[Known gaps](../../../../docs/kdos/06-reference/known-gaps.md#audacity-reports-a-recording-error-on-a-machine-with-no-microphone)).
