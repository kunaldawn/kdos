## About
[FLAC]{.idx} is the Free Lossless Audio Codec. A lossless codec makes sound files smaller
without discarding any of the sound. The port installs the libraries `libFLAC` and `libFLAC++`
and the `flac` and `metaflac` commands. Programs read and write `.flac` files through it, among
them [libsndfile](#port-libsndfile), [gst-plugins-good](#port-gst-plugins-good),
[sdl2-mixer](#port-sdl2-mixer), [audacity](#port-audacity) and [chromium](#port-chromium).

It is one of the hot libraries the tree builds with `-O3`, a higher optimisation level than its
usual `-O2`, and with link-time optimisation, which optimises across source files at the link
(see [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port)).

## Flags
- `${CFLAGS/-O2/-O3}` — Raise the exported `CFLAGS` and `CXXFLAGS`, the variables that carry the
  compiler options for C and C++, from `-O2` to `-O3`. flac's `configure` puts its own
  `-O3 -funroll-loops` ahead of the caller's `CFLAGS`, and the compiler obeys the last level it
  is given, so the tree's `-O2` would otherwise win.
- `-flto=auto` — Compile and link with link-time optimisation. The flag is in `CFLAGS`,
  `CXXFLAGS` and `LDFLAGS`, the last being the options for the link step.
- `-frandom-seed=flac` — Fix the seed GCC names each object's `.gnu.lto_*` sections with, so the
  objects are the same bytes on every build.
- `AR=gcc-ar` — With `NM=gcc-nm` and `RANLIB=gcc-ranlib`: index archives through GCC's LTO
  plugin. An archive is a static library, a file of compiled objects with an index of the
  symbols in them. flac links its programs against internal static archives (`libgrabbag`,
  `libutf8` and the rest) whose objects hold LTO bytecode only. binutils' own `ar` and `nm` load
  no plugin here, so they would leave each archive's index empty, and the link of `flac` would
  fail on every symbol in it (see
  [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port)).
- `--enable-ogg` — Ogg FLAC, which is FLAC audio inside an Ogg container, through
  [libogg](#port-libogg). It is configure's default, written out in the recipe. Even so,
  configure only warns, and builds without it, when libogg is missing.
- `--disable-version-from-git` — Take the version from `configure` alone, not from the tag,
  commit hash and date git reports for a `.git` directory in the source tree. The release archive
  carries no `.git`, so the switch makes the choice explicit and changes nothing in this build.
- `--disable-doxygen-docs` — With `--disable-examples`: build neither the API reference, which
  Doxygen generates, nor the example programs.
