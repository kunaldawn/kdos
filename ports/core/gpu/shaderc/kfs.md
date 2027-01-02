## About

shaderc is Google's shader compiler: `glslc`, which Vulkan projects run while they build, and
`libshaderc`. [gtk4](#port-gtk4), [blender](#port-blender) and [libggml](#port-libggml) need it.

## Flags

- `SHADERC_SYSTEM_DEPS=ON` — the patch's switch: build with the installed glslang and SPIRV-Tools.
- `SHADERC_SKIP_TESTS=ON`, `SHADERC_SKIP_EXAMPLES=ON`, `SHADERC_SKIP_COPYRIGHT_CHECK=ON` — no tests, examples or licence check.
- `SHADERC_ENABLE_WERROR_COMPILE=OFF` — a warning does not stop the build.

## Patches

- `shaderc-system-deps.patch` — finds glslang and SPIRV-Tools with CMake in place of `third_party/`, which the release leaves empty, and writes `build-version.inc` itself.

## Notes

- `DEPS` names the glslang and SPIRV-Tools revisions of a release. Pick the shaderc version that matches
  those ports, and move it when either moves.
- `build.sh` deletes the static libraries. Built this way they lack glslang and SPIRV-Tools, and a
  program that took one from its pkg-config file would not link.
