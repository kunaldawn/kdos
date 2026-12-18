## About
[MLT]{.idx} is the multimedia framework that video editors are built on. An editor hands it a
timeline and MLT renders the result. The package holds two things:

- a library, `libmlt`, with its C++ wrapper `libmlt++`. It composes producers, filters,
  transitions and consumers into a timeline and renders it. A producer supplies picture and sound,
  a filter changes them, a transition combines two tracks, and a consumer receives the result,
  such as a window or a file.
- the `melt` command, which plays or renders an MLT XML project from the command line.

Almost everything MLT can do lives in modules. A module is a loadable library under
`/usr/lib/mlt-7` that wraps one library or one family of effects, so most of the flags below
choose which modules get built. In this tree [kdenlive](#port-kdenlive),
[shotcut](#port-shotcut) and [krita](#port-krita) link it.

## Flags
- `-DCMAKE_DISABLE_FIND_PACKAGE_JACK=ON` — makes CMake's `find_package(JACK)`, the call that looks
  for the JACK audio server's library, fail whatever is installed. The `jackrack` directory then
  builds no `mltjackrack` module, which is MLT's JACK consumer and JACK-hosted LADSPA rack. It
  still builds `mltladspa`, which hosts LADSPA, LV2 and VST2 audio plugins inside MLT itself.
  KDOS passes the switch because [pipewire](#port-pipewire) installs a JACK library and `jack.pc`
  in an earlier phase and is not in `depends`. Without the switch the package would carry a
  module linking a library it does not declare.
- `-DGPL=ON` — with `-DGPL3=ON`: allows the modules that are under the GPL licence. With `GPL`
  off, upstream turns off normalize, openfx, plusgpl, qt6, resample, rubberband, vidstab and xine,
  and LADSPA hosting is a configuration error. `GPL3` adds the `vqm` video-quality transition to
  the Qt module. Both are upstream's defaults, named. In this list "named" means the recipe
  passes the flag anyway, so the choice is written down.
- `-DCLANG_FORMAT=OFF` — builds no formatting target. That target looks for `clang-format`
  version 14 exactly. It formats source and builds nothing. Upstream's default is on.
- `-DBUILD_DOCS=OFF` — builds no API reference with Doxygen, a tool that generates documentation
  from source comments. Upstream's default, named.
- `-DMOD_AVFORMAT=ON` — builds the FFmpeg module, MLT's decoder and encoder for nearly every
  format. `-DUSE_AVDEVICE=ON` adds libavdevice's capture inputs to it. Both are upstream's
  defaults, and the module makes [ffmpeg](#port-ffmpeg) a hard requirement.
- `-DMOD_DECKLINK=OFF` — builds no module for Blackmagic Design DeckLink capture and playback
  cards. The module carries the SDK headers, but at run time it loads `libDeckLinkAPI.so`,
  Blackmagic's driver library, and nothing in this tree provides that. Upstream's default is on.
- `-DMOD_NDI=OFF` — builds no NewTek NDI network video module. It needs the NDI SDK, which is not
  a port. Upstream's default, named.
- `-DMOD_GLAXNIMATE_QT6=ON` — builds the producer that plays Glaxnimate and Lottie vector
  animations. It compiles the copy of Glaxnimate's own source that ships under
  `src/modules/glaxnimate/glaxnimate`, against Qt 6. Upstream's default is off.
- `-DMOD_OPENCV=OFF` — builds no `opencv.tracker` filter, so Kdenlive has no Motion Tracker effect
  and Shotcut no object tracking. The filter needs OpenCV's `tracking` module.
  [opencv](#port-opencv), with the numerical libraries it brings, would make Kdenlive too large
  for the installation medium, which carries it. Upstream's default, named.
- `-DMOD_SPATIALAUDIO=ON` — builds the ambisonic (surround sound field) audio filters, through
  [libspatialaudio](#port-libspatialaudio). Upstream's default is off.
- `-DMOD_JACKRACK=ON` — with `-DUSE_LV2=ON` and `-DUSE_VST2=ON`: builds the `jackrack` directory,
  where LADSPA hosting lives. LV2 plugins load through [lilv](#port-lilv). VST2 plugins load
  through MLT's own host, written against the `vestige.h` header it carries. LADSPA hosting
  itself, `USE_LADSPA`, is left at its default of on, and the [ladspa](#port-ladspa) header must
  be present or configuration stops. All are upstream's defaults, named.
- `-DMOD_MOVIT=ON` — builds the GPU effects module, through [movit](#port-movit). It requires
  OpenGL and, on Linux, X11's client library, which is why [libglvnd](#port-libglvnd) and
  [libX11](#port-libX11) are in `depends`.
- `-DMOD_QT6=ON` — builds the Qt 6 module: image and text producers, Kdenlive's title producer, the
  audio visualisation filters, and Qt-drawn blend, crop, shadow and GPS-overlay effects.
  `-DMOD_GDK=ON` is its GdkPixbuf and Pango counterpart, an image and text producer of its own.
- `-DMOD_RTAUDIO=ON` — builds the audio consumer that plays sound through
  [rtaudio](#port-rtaudio). When `rtaudio.pc` is missing, upstream falls back to its own copy of
  RtAudio over ALSA and PulseAudio.
- `-DMOD_SDL1=OFF` — with `-DMOD_SDL2=ON`: builds the SDL 2 preview consumer and leaves out the
  SDL 1.2 one. Both are upstream's defaults, named.
- `-DMOD_XINE=ON` — builds MLT's deinterlacing module. Its yadif and other deinterlacers come from
  xine and are compiled from MLT's own source, so the module links no xine library.
- `-DMOD_FREI0R=ON` — and the remaining `MOD_` switches (`KDENLIVE`, `NORMALIZE`, `OLDFILM`,
  `OPENFX`, `PLUS`, `PLUSGPL`, `RESAMPLE`, `RUBBERBAND`, `RNNOISE`, `SOX`, `VIDSTAB`, `VORBIS`,
  `XML`): each builds one module at upstream's default of on, named. Upstream requires the library
  of each module that has one (frei0r, libsamplerate, rubberband, rnnoise, SoX, vid.stab, Vorbis,
  libxml2), so a missing one stops the configure, and each is in `depends`. The Plus module links
  [libebur128](#port-libebur128) when pkg-config finds it and compiles its own copy otherwise.
- `-DSWIG_PYTHON=OFF` — builds no Python bindings, the `mlt7` module. Upstream's default, named.

## Patches
- `melt-include-missing-system-headers.patch` — adds `<sys/time.h>` and `<sys/select.h>` to `src/melt/io.c`, which uses `struct timeval`, `FD_ZERO`, `FD_SET` and `select()` without including the headers that declare them.
- `mlt-man-link-destdir.patch` — makes the install step that links `melt.1` to `melt-<major>.1` run inside `$DESTDIR`, the staging directory the package is assembled in. Upstream runs it in the live `/usr/share/man/man1`, so a staged install would write outside the package and leave the package without the link.

## Notes
`build.sh` ends with `test -L "$PKG/usr/share/man/man1/melt.1"`. That line fails the build if the
package lacks the man page link that the second patch makes.

The libplacebo module is not named in `build.sh`, yet the package carries it. Upstream's
`MOD_PLACEBO` defaults to on. It builds the module only when pkg-config finds `libplacebo` 5.229
or newer, and drops it without an error otherwise. [libplacebo](#port-libplacebo) is not in this
port's own `depends`. It arrives through [ffmpeg](#port-ffmpeg), which is built with
`--enable-libplacebo`, so the package carries `libmltplacebo.so` for as long as ffmpeg keeps that
dependency.
