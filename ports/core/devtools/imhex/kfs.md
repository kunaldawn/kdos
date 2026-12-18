## About
[ImHex]{.idx} is a hex editor: a program that shows the raw bytes of a file as hexadecimal
numbers and lets you change them. It is made for reverse engineering, which is working out how a
file or a program is put together when you have no description of it. Beside the hex view it has:

- a pattern language that decodes a file's structures into a tree,
- a disassembler built on Capstone,
- data inspectors,
- diffing,
- hashing,
- YARA rules,
- decompression of archive formats.

It draws its own interface with Dear ImGui in a GLFW window. The port also installs the
ImHex-Patterns library from its second source. That library holds the patterns, magic files,
encodings and constants the editor ships with.

## Flags
- `-DFMT_DEPRECATED_HEAVY_CORE` — Added to `CXXFLAGS`, the options every C++ compile gets. It
  defines a name that the fmt formatting library tests. The pattern language calls `fmt::format`
  with only `<fmt/core.h>` included. From fmt 12 on, `core.h` includes `format.h` only when
  `FMT_DEPRECATED_HEAVY_CORE` is defined, and [fmt](#port-fmt) is the system copy
  (`USE_SYSTEM_FMT=ON`).
- `-DCMAKE_INSTALL_RPATH='$ORIGIN'` — Gives every installed library and plugin an `$ORIGIN` run
  path. A run path is a list of directories, stored in a binary, where the loader searches for the
  libraries that binary needs, and `$ORIGIN` stands for the directory the binary is in.
  `ui.hexpluglib` needs `fonts.hexpluglib`, and the builtin, diffing and disassembler plugins
  need `ui.hexpluglib`. Each asks for the other by bare name, and all of them are in
  `/usr/lib/imhex/plugins`. ImHex loads the two libraries first by full path. The loader of
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS uses, does not
  reuse a library loaded by path to satisfy a later bare-name dependency, so each plugin finds its
  sibling through the run path. Without it the builtin plugin does not load, no subcommand exists,
  and every command-line run aborts on an empty `std::function`.
- `-DIMHEX_OFFLINE_BUILD=ON` — Downloads nothing at build time. Without it the install step
  `git clone`s ImHex-Patterns. With it, the build installs the patterns from a directory named
  `ImHex-Patterns` inside the source or beside it, and the `mv` before the configure makes that
  directory.
- `-DIMHEX_IGNORE_BAD_CLONE=ON` — Skips a check that stops the configure when a directory under
  `lib/external` or `lib/third_party` is empty. An empty directory there is the sign of a git
  clone without its submodules.
- `-DIMHEX_USE_GTK_FILE_PICKER=OFF` — Opens files through the FileChooser portal
  (`NFD_PORTAL`), not a GTK dialog. A portal is a desktop service that shows the dialog on the
  program's behalf. This is upstream's default; on KDOS the portal is
  [xdg-desktop-portal-kde](#port-xdg-desktop-portal-kde).
- `-DIMHEX_STRICT_WARNINGS=OFF` — Does not turn on ImHex's warnings-as-errors set, which is on by
  default. With that set on, a compiler warning stops the build.
- `-DIMHEX_STRIP_RELEASE=OFF`, `-DIMHEX_COMPRESS_DEBUG_INFO=OFF` — Leave stripping, the removal
  of symbol and debugging information from a binary, to kpkg (the release build would otherwise
  link with `-s`), and do not compress debug sections.
- `-DIMHEX_DISABLE_STACKTRACE=ON` — Builds without stack traces in crash reports. A stack trace
  is the list of function calls that led to the crash. ImHex takes them from `<stacktrace>` with
  `libstdc++exp` when a test program using it links and runs, and otherwise from libbacktrace or
  `execinfo.h` when CMake finds one.
- `-DIMHEX_BUNDLE_DOTNET=OFF`, `-DCMAKE_DISABLE_FIND_PACKAGE_CoreClrEmbed=ON` — Build without the
  .NET scripting runtime and keep CMake from searching for it. The tree carries no .NET.
- `-DIMHEX_BUNDLE_PLUGIN_SDK=OFF` — Does not install the plugin SDK, the files someone would
  build their own plugin against. `build.sh` also removes any `share/imhex/sdk` the install
  leaves.
- `-DIMHEX_ENABLE_UNIT_TESTS=OFF`, `-DIMHEX_ENABLE_PLUGIN_TESTS=OFF` — Build no tests.
- `-DUSE_SYSTEM_CAPSTONE=ON`, `-DUSE_SYSTEM_NLOHMANN_JSON=ON`, `-DUSE_SYSTEM_FMT=ON`,
  `-DUSE_SYSTEM_YARA=ON` — Link [capstone](#port-capstone), [nlohmann-json](#port-nlohmann-json),
  [fmt](#port-fmt) and [yara](#port-yara) from the tree instead of the copies under
  `lib/third_party`.
- `-DUSE_SYSTEM_LLVM=OFF` — Builds the bundled `llvm-demangle` instead of looking for LLVM's
  Demangle component.
- `-DCMAKE_DISABLE_FIND_PACKAGE_X11=ON` — Keeps the ImGui backend from finding and linking
  libX11. The window comes from [GLFW](#port-glfw), and ImHex itself calls no Xlib.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_ZLIB=ON`, `-DCMAKE_REQUIRE_FIND_PACKAGE_BZip2=ON`,
  `-DCMAKE_REQUIRE_FIND_PACKAGE_LibLZMA=ON`, `-DCMAKE_REQUIRE_FIND_PACKAGE_ZSTD=ON`,
  `-DCMAKE_REQUIRE_FIND_PACKAGE_LZ4=ON` — Make each compression library of the decompress plugin
  a hard requirement. A missing one then stops the configure instead of dropping that
  format.

## Patches
- `fix-lfs64.patch` — Makes miniaudio and the disk provider call `fopen` and `lseek` where, on Linux, they call `fopen64` and `lseek64`. musl has no `*64` variants; its `off_t`, the type that holds a position in a file, is 64-bit.
- `no-update.patch` — Drops the `updater` subdirectory from `main/CMakeLists.txt`, so `imhex-updater` is not built. That program downloads one of upstream's release packages (an AppImage, Flatpak, Snap, `.deb`, `.rpm` or Arch package) and installs it with the matching package manager (`apt`, `rpm`, `pacman`, `flatpak` or `snap`, or a copy over the AppImage), run through `sudo` with a password read by `zenity`. Its source also stops with `#error` on any processor but x86_64 and aarch64.
- `no-werror.patch` — Removes `-Werror`, the compiler option that turns every warning into an error, from the pattern language library's compile options.
- `no-network.patch` — Removes the startup task that checks for updates and posts telemetry, and the background task that uploads the crash log after a crash. With both gone, the program does not contact its server on its own.

## Notes
- **The pattern library must be renamed.** The second source unpacks as
  `ImHex-Patterns-ImHex-v<version>` beside the source. `build.sh` renames it to `ImHex-Patterns`,
  the sibling directory the offline build looks for. Without the rename the package carries no
  patterns, magic or encodings, and the build does not say so.
- **The menu icon is a PNG.** `build.sh` uses `rsvg-convert` to turn upstream's
  `resources/icon.svg`, a vector drawing, into a 256-pixel `hicolor` PNG. See
  [Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)
  for how the session resolves an `Icon=`.
