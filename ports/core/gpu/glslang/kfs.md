## About

glslang compiles GLSL and HLSL shaders to SPIR-V. [shaderc](#port-shaderc), [ffmpeg](#port-ffmpeg) and
[libplacebo](#port-libplacebo) build on it. The recipe builds it twice, shared and static, into one
package.

## Flags

- `-DALLOW_EXTERNAL_SPIRV_TOOLS=ON` — uses the [spirv-tools](#port-spirv-tools) port; the release archive has no copy.
- `-DENABLE_OPT=ON` — optimises SPIR-V, and every CMake user then needs `SPIRV-Tools-opt` too.
- `-DGLSLANG_TESTS=OFF` — builds no tests.

## Notes

- The static build must be installed second. Both write the same CMake files, so the last one decides:
  a program that finds glslang with CMake, as shaderc does, links it statically. `-lglslang` gives the
  shared library.
- `build.sh` adds a `.so.0` link for each library.
