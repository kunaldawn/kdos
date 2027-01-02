## About

[Warzone 2100]{.idx} is a real-time strategy game set after a nuclear war.

## Flags

- `-DWZ_SKIP_ELF_SEPARATE_DEBUG=ON` — Write no `.debug` file.
- `-DWZ_ENABLE_WARNINGS_AS_ERRORS=OFF` — Upstream's default stops on any new compiler warning.
- `-DWZ_INCLUDE_TERRAIN_HIGH=ON`, `-DWZ_DOWNLOAD_PREBUILT_PACKAGES=OFF` — Encode the terrain
  textures here, which is slow, and do not download them.
- `-DWZ_DISABLE_FETCHCONTENT_GIT_CLONE=ON` — Stop when [vulkan-headers](#port-vulkan-headers) is too
  old; do not clone them.
- `-DWZ_USE_SYSTEM_LIBJPEG_TURBO=ON` — Use the port, not the bundled copy.
- `-DENABLE_DOCS=ON` — Without [asciidoctor](#port-asciidoctor) the manual drops out with only a
  warning.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_Fribidi=ON`, `-DCMAKE_REQUIRE_FIND_PACKAGE_Miniupnpc=ON` — Without
  the first, right-to-left text is missing; without the second, a bundled copy is compiled in.

## Patches

- `no-update-check.patch` — Fetches nothing from `data.wz2100.net` at the start, and reports the check as failed, so that nothing waits for it.
- `vulkan-colorspace.patch` — Uses a colour space name that the tree's Vulkan-Hpp has.

## Notes

- **The campaign videos are not shipped.** To add them, copy upstream's `sequences.wz` into
  `/usr/share/warzone2100/`.
- **The hosting scripts** are deleted, because they hold a systemd unit.
- **The icon.** Upstream installs it where no lookup reads it, so `build.sh` puts one into
  `hicolor`.
