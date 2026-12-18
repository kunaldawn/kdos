## About
[Avidemux]{.idx} is a video editor for cutting, filtering and re-encoding. It trims and joins
clips and applies filters. It then writes the result through one of its encoders, or copies the
audio and video streams as they are.

The port builds the Qt 6 application `avidemux3_qt6`, the command-line front end and the plugins
for both. Avidemux's core carries a private FFmpeg release under
`avidemux_core/ffmpeg_package`. Avidemux patches that copy and links it as its own `libADM6av*`
libraries, so it is separate from the [ffmpeg](#port-ffmpeg) port.

## Flags
- `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` — Lets CMake accept a project written for a CMake older
  than 3.5. Each part's `CMakeLists.txt` names the oldest CMake it supports with
  `cmake_minimum_required`, and these floors run from 2.6 to 3.0. The tree's CMake 4 refuses any
  floor below 3.5 (see
  [An old CMake policy floor](../../../../docs/kdos/05-developer/build-troubleshooting.md#an-old-cmake-policy-floor)).
- `-DFAKEROOT="$PKG"` — Tells the later parts where to look for the core's headers and CMake
  files. `$PKG` is the staging directory the package is made from, and each part is installed
  into it before the next part is configured.
- `-DENABLE_QT6=True` — Used with `-DQT6=ON` and
  `-DLRELEASE_EXECUTABLE=/usr/lib/qt6/bin/lrelease`. Together they build the GUI and the Qt
  plugins against Qt 6, with Qt 6's `lrelease`.
- `-DOPENGL=ON` — One entry of `_features`, the one list of features that every part's
  configure run gets; this bullet covers the rest of the list too. Each feature is named, on or
  off, because a missing library otherwise drops its plugin and leaves only a configure message
  to say so.
  On: OpenGL, ALSA and PulseAudio output, x264, x265, libvpx, Opus with its encoder, LAME,
  Vorbis, FAAD, TwoLAME, FreeType, Fontconfig, FriBidi, the built-in tinyPy script engine, and
  the system's libass and libmad in place of Avidemux's copies.
  Off: SDL; JACK, aRts, ESD and OSS sound; VDPAU, NVENC and XVideo; and gettext. VA-API is off
  because Avidemux's VA-API code needs libva's X11 back end, which the [libva](#port-libva) port
  does not build. FDK AAC is left out so the build stays redistributable. VapourSynth, AOM, FAAC,
  Aften, dcaenc, libdca, Xvid and OpenCORE AMR are off because they are not ports.

## Patches
- `no-update-check.patch` — Sets the default of the `update.enabled` preference to 0, so Avidemux does not ask avidemux.org for a newer release at every start. You can turn the check back on with the same preference.
- `ffmpeg-mathops-shift.patch` — Adds a patch to `avidemux_core/ffmpeg_package/patches/upstream/`, the list of patches Avidemux applies to its FFmpeg. The added patch changes x86 inline assembly in `libavcodec/x86/mathops.h`: it hands the instruction a masked immediate when the shift count is a constant, and `%cl` otherwise. That FFmpeg build uses link-time optimisation, and under it a constant count outside 0 to 31 reaches the assembler, which rejects it ([A shift count out of range in inline assembly](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-shift-count-out-of-range-in-inline-assembly)).
- `musl-glibc-calls.patch` — Covers two things that glibc has and musl, the C library KDOS is built on, does not: `<execinfo.h>` and `canonicalize_file_name()`. The crash handler keeps its backtrace for glibc; on musl a crash reports its message and source line and exits. The data directories are resolved with `realpath(path, NULL)`, the POSIX equivalent ([A glibc-only call on musl](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-glibc-only-call-on-musl)).
- `qt6-moc-headers-only.patch` — Leaves only headers in two `ADM_QT_WRAP_CPP` lists, the job control's and the updater's. These lists name the files that moc, Qt's code generator, is run on. Qt 6 refuses a `.cpp` there unless a target is named, and these two `.cpp` files declare no `Q_OBJECT` class, so moc has nothing to generate from them ([A source file in a moc list](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-source-file-in-a-moc-list)).
- `qt6-no-cxx11.patch` — Drops the `-std=c++11` that the GUI's `CMakeLists.txt` adds. That option lands on the compile line after the C++17 that Qt 6 needs, and the later one wins ([An older standard after CMake's](../../../../docs/kdos/05-developer/build-troubleshooting.md#an-older-standard-after-cmakes)).
- `mp4-menu-sentinel.patch` — Ends the MP4 muxer's format menu with an empty entry `{}` instead of `NULL`. musl's C++ headers define `NULL` as `nullptr`, which cannot initialise the entry's integer field ([`NULL` used as an integer](../../../../docs/kdos/05-developer/build-troubleshooting.md#null-used-as-an-integer)).
- `x265-stat-filename.patch` — Writes the two-pass log name into x265's `param.rc.statFileName` with `snprintf` instead of assigning a `strdup`ed pointer to it, because that member is a fixed `char` array ([A library member whose type changed](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-library-member-whose-type-changed)).
- `fluxsmooth-table-size.patch` — Gives the FluxSmooth filter's `scaletab_MMX` table 65536 entries, the number `initScaleTab()` fills. Declared with 65535 entries, the table takes the loop's last write past its end.

## Notes
- **The build order.** Avidemux is built in parts, and each part needs the ones before it to be
  installed. The `_part` function in `build.sh` configures, builds and installs one part into
  `$PKG`. It is run in the order of upstream's `bootStrap.bash`: the core, the Qt 6 GUI, the
  command-line front end, then the plugins once for each interface (`COMMON`, `QT4`, `CLI` and
  `SETTINGS`). `QT4` is Avidemux's name for its Qt interface, whatever the Qt version.
- **English only.** The Qt translations under `/usr/share/avidemux6/qt6/i18n` are removed, and
  the interface falls back to its source strings.
- **The menu entry is replaced.** Upstream's entry runs `avidemux3_qt5`, which this build does
  not make, and has no `StartupWMClass`, the line that names the window an entry belongs to.
  With no organisation domain set, Qt takes the Wayland app_id (the name a window gives the
  desktop) from the program name, `avidemux3_qt6`. The entry claims no MIME type, so it is not
  offered as the program that opens a kind of file: the video types belong to the players.
