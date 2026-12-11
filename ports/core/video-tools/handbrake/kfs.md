## About
[HandBrake]{.idx} is a video transcoder: a program that converts video from one format to
another. It converts video files and unencrypted DVDs and Blu-rays to MP4, MKV and WebM, and has
presets for devices.

The port installs both programs: `ghb`, the GTK 4 application, and `HandBrakeCLI`, for the
command line. Both are built on `libhb`, HandBrake's library. This build links `libhb`
statically, which means its code is copied into the programs. The copies of FFmpeg, x265 (8, 10
and 12 bit), SVT-AV1, dav1d, zimg, libdvdread, libdvdnav and libbluray that HandBrake pins are
linked in the same way.

## Flags
- `--disable-df-fetch` — Makes a contrib archive missing from `download/` a build error instead
  of a download. The contribs are the bundled libraries above. Each archive is a source of this
  recipe, and `build.sh` copies it into `download/` under the name its `contrib/*/module.defs`
  fetches. HandBrake checks each against the sha256 in that file as it extracts it.
- `--enable-gtk` — Builds the GTK application, `ghb`, as well as `HandBrakeCLI`.
- `--enable-x265` — Used with `--enable-numa`. Together they build the x265 HEVC encoder at 8, 10
  and 12 bit, with its NUMA support through [numactl](#port-numactl). Both are upstream's Linux
  defaults, and the recipe passes them by name.
- `--disable-fdk-aac` — Leaves out the FDK AAC encoder. Enabling it builds HandBrake's FFmpeg
  with `--enable-nonfree`, and the resulting binary cannot be redistributed. FFmpeg's own AAC
  encoder is used.
- `--disable-nvenc` — Used with `--disable-nvdec`, `--disable-qsv` and `--disable-vce`. Together
  they leave out every NVIDIA, Intel and AMD hardware encoder and decoder. NVIDIA's and AMD's
  need vendor SDKs that are not ports. Intel's Quick Sync would link [libvpl](#port-libvpl),
  which is a port, but this build does not link it, and HandBrake encodes on the processor.
- `--enable-libdovi` — Carries Dolby Vision metadata through a transcode, with
  [libdovi](#port-libdovi). Upstream turns the feature on when it finds `cargo` and `cargo-c`,
  and then builds its own libdovi with `cargo fetch`, which needs the network. With
  `system-libdovi.patch` the libdovi port is linked instead.
- `CFLAGS="${CFLAGS/-std=gnu11/}"` — Removes the tree's C standard from `CFLAGS`, the options
  given to the C compiler. HandBrake's make system adds `CFLAGS` to every C and C++ compile, its
  own and each bundled library's, and each of those names its own standard
  ([C flags handed to the C++ compiler](../../../../docs/kdos/05-developer/build-troubleshooting.md#c-flags-handed-to-the-c-compiler)).

## Patches
- `system-libdovi.patch` — Drops `contrib/libdovi` from the modules `make/include/main.defs` builds when the libdovi feature is on, so no libdovi is fetched or compiled. It also adds the pkg-config module `dovi` to the libraries `HandBrakeCLI` links (`test/module.defs`). The GTK build already takes `dovi` from pkg-config in `gtk/meson.build`.

## Notes
- **Why the bundled libraries.** HandBrake's FFmpeg carries patches of its own that the
  [ffmpeg](#port-ffmpeg) port does not have. MP4 and MOV metadata, DVD and PGS subtitles, and
  Dolby Vision RPU side data are among them. `libhb` is written against that one release. The
  other contribs are pinned the same way, and the system's copies of them are not used.
- **The menu icon.** Upstream installs only the scalable icon and keeps the raster sizes in its
  tree. `build.sh` installs the 32, 128 and 256 pixel PNGs as well.
- **The menu entry is replaced** to add `StartupWMClass=fr.handbrake.ghb`, which upstream's entry
  lacks. That value is the application's Wayland app_id, the name its window gives the desktop.
  The entry claims no MIME type, so HandBrake is not offered as the program that opens a kind of
  file: a transcoder is opened on purpose, and the video types belong to the players.
