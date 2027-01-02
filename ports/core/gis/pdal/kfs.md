## About

[PDAL]{.idx} reads, filters and converts point clouds, such as lidar scans, with the `pdal` command.
It is built on [gdal](#port-gdal), and [qgis](#port-qgis) links it.

## Flags

- `-D WITH_GCS=OFF` — No Google Cloud Storage.
- `-D WITH_BACKTRACE=OFF` — No stack trace on a crash, which would link libunwind when found.
- `-D WITH_ABSEIL=OFF` — Upstream uses it for debugging tests only.
- `-D WITH_COMPLETION=OFF` — Upstream installs the bash completion only where its directory exists
  already, so `build.sh` installs it.
- `-D BUILD_TOOLS_LASDUMP=ON` — Builds `lasdump`, which prints a LAS file.
- `-D BUILD_PLUGIN_DRACO=ON`, `-D BUILD_PLUGIN_HDF=ON`, `-D BUILD_PLUGIN_ICEBRIDGE=ON`,
  `-D BUILD_PLUGIN_E57=ON`, `-D BUILD_PLUGIN_PGPOINTCLOUD=ON`, `-D BUILD_PLUGIN_TRAJECTORY=ON` — The
  plugins whose libraries are ports. Every plugin is off by default.

## Patches

- `10-zstd.patch` — Finds zstd through pkg-config. The [zstd](#port-zstd) port has no CMake package, and upstream's lookup then drops zstd support in silence.
