## About
[HandBrake]{.idx} converts video files, and DVDs and Blu-rays without copy protection, to MP4, MKV
and WebM. `ghb` is the GTK 4 program and `HandBrakeCLI` the command.

## Flags
- `--disable-df-fetch` — Stop when a bundled library's archive is missing. The default downloads it.
- `--disable-fdk-aac` — Its licence would forbid sharing the package.
- `--disable-nvenc`, `--disable-nvdec`, `--disable-qsv`, `--disable-vce` — Encode on the processor
  only. The NVIDIA and AMD kits are not ports.
- `--enable-libdovi` — Keep Dolby Vision data, through [libdovi](#port-libdovi).

## Patches
- `system-libdovi.patch` — Links the libdovi port. Upstream downloads and builds its own.

## Notes
HandBrake uses its own FFmpeg, x265 and other libraries, because it needs its changes to them. Each
archive is a source of this recipe, and its version comes from `contrib/*/module.defs`. On a version
bump, update the sources and the file names in the loop from there.

Keep the line that takes `-std=gnu11` out of `CFLAGS`. HandBrake
[gives these flags to C++](../../../../docs/kdos/05-developer/build-troubleshooting.md#c-flags-handed-to-the-c-compiler)
too.

Upstream's desktop entry has no `StartupWMClass`, so `build.sh` writes its own. It claims no file
types, so a video opens in a player.
