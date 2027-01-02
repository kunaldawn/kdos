## About
[ImHex]{.idx} is a hex editor for reverse engineering. It has a pattern language that decodes a file
into a tree, a disassembler, and YARA rules. The package holds upstream's pattern library.

## Flags
- `-DFMT_DEPRECATED_HEAVY_CORE` — Without it [fmt](#port-fmt) 12 hides `fmt::format` from the pattern language.
- `-DIMHEX_OFFLINE_BUILD=ON` — Takes the patterns from `ImHex-Patterns` beside the source, and clones nothing.
- `-DIMHEX_IGNORE_BAD_CLONE=ON` — Allows the empty submodule directories.
- `-DIMHEX_STRICT_WARNINGS=OFF` — No warnings as errors.
- `-DIMHEX_DISABLE_STACKTRACE=ON` — Otherwise the backend depends on what CMake finds.
- `-DIMHEX_BUNDLE_DOTNET=OFF`, `-DCMAKE_DISABLE_FIND_PACKAGE_CoreClrEmbed=ON` — There is no .NET in the tree.
- `-DCMAKE_DISABLE_FIND_PACKAGE_X11=ON` — The window is [GLFW](#port-glfw)'s.

## Patches
- `fix-lfs64.patch` — Calls `fopen` and `lseek`, because musl has no `*64` names.
- `no-update.patch` — Does not build the updater, which installs other distributions' packages with `sudo`.
- `no-werror.patch` — Drops `-Werror` from the pattern language.
- `no-network.patch` — Removes the update check, the telemetry and the crash upload.

## Notes
- **Keep `$ORIGIN`** as `CMAKE_INSTALL_RPATH`. musl does not match a library loaded by path to a later
  bare name, so without it the builtin plugin does not load and every command-line run aborts.
- **Keep the `mv`.** The pattern library unpacks under another name, and without the rename the package
  has no patterns and the build does not say so.
