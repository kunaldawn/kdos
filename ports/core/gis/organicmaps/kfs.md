## About

Organic Maps is an offline map application built on OpenStreetMap data, with search and
turn-by-turn routing for walking, cycling and driving.

The port builds its Qt 6 desktop program, `OMaps`, and installs it with the data directory it
reads. That directory carries the whole world at low zoom (`World.mwm` and `WorldCoasts.mwm`).
Detailed regions are `.mwm` files of the same data version. The program's own downloader fetches
them over the network, or you place them by hand in its writable data directory under
`~/.local/share` for a machine that stays offline.

## Flags

- `-DWITH_SYSTEM_PROVIDED_3PARTY=ON` — Builds against the tree's libraries rather than the copies
  under `3party/`: [boost](#port-boost), [expat](#port-expat), [gflags](#port-gflags),
  [jansson](#port-jansson), [pugixml](#port-pugixml), [utfcpp](#port-utfcpp),
  [glm](#port-glm), [fast-double-parser](#port-fast-double-parser), ICU, FreeType and HarfBuzz.
  The three it has no system form for here are later sources of the recipe (see Notes).
- `-DBUILD_SHARED_LIBS=OFF` — Links the project's internal libraries into `OMaps` as static
  archives, so the package carries one program and no private shared libraries.
- `-DBUILD_DESIGNER=OFF` — Upstream's default. It builds the ordinary desktop application, not
  the map-style designer variant, which links the map generator.
- `-DBUILD_STANDALONE=ON` — The switch upstream's `tools/unix/build_omim.sh` sets for a standalone
  desktop build. Its one effect beyond a status message is the `macdeployqt` step that
  `no-macdeployqt.patch` removes, so with the patch applied it does not change what is built.
- `-DSKIP_TESTS=ON` — Leaves out the unit tests, none of which is installed. Against system
  libraries the drape tests also require a system GoogleTest (`find_package(GTest REQUIRED)`),
  which `depends` does not name.
- `-DSKIP_TOOLS=ON` — Leaves out the map generator's tools and the developer tools, none of which
  is installed. With the tests gone, the search quality tools would not link: their
  `search_tests_support` links `editor_tests_support`, which only a test build defines.
- `-DSKIP_QT_GUI=OFF`, `-DPYBINDINGS=OFF`, `-DUSE_PCH=OFF` — Upstream's defaults, named here. The
  Qt program is built, the Python bindings are not, and no precompiled headers are used.
- `-DUSE_CCACHE=OFF` — Does not compile through ccache, a tool that caches compiler output.
  Upstream turns it on by default.
- `-DCMAKE_EXE_LINKER_FLAGS_RELEASE="$LDFLAGS"` — Puts the tree's link flags back on every
  program. On Linux, when it finds `ld.lld` (or else `ld.gold`), upstream sets
  `CMAKE_EXE_LINKER_FLAGS` to `-fuse-ld=lld` (or `-fuse-ld=gold`) outright. That replaces the
  value CMake took from `LDFLAGS`. The per-configuration variable is added after it in a Release
  build, so the flags return there.

## Patches

- `libs-hack.patch` — Stops `3party/CMakeLists.txt` from adding the bundled glaze. When system libraries are in use, it also stops it from adding the bundled glfw and imgui, which only the developer sandbox links. It drops the glaze test from the platform tests as well, with its link to `glaze::glaze`.
- `no-dev-sandbox.patch` — Removes `dev_sandbox`, the developer's rendering sandbox, from the desktop build.
- `no-macdeployqt.patch` — Removes the post-build step that runs `macdeployqt` on the program for a standalone build. That step bundles Qt into a macOS application and fails anywhere else.
- `use-internal-protobuf.patch` — Moves the `add_subdirectory(protobuf)` line out of the block that runs only without system libraries, so the project's own protobuf fork is built in both cases. The system-library branch looks for no protobuf at all, and without the fork the `protobuf` target that `libs/indexer` links would not exist.
- `version-from-environment.patch` — Makes `tools/unix/version.sh` take the version's date and commit count from `OM_VERSION_DATE` and `OM_VERSION_COUNT` when the first is set. A release archive is not a git work tree, and the script would otherwise make the build date the version the program reports. `build.sh` sets both from the recipe's `_tag`, which has the form `<date>-<count>-linux`.
- `skip-search-test-support.patch` — Builds `search_tests_support` and `search_quality` only when the tools or the tests are built. With both left out, those libraries link test libraries that are never defined.

## Notes

**Empty submodules.** A git submodule is another repository that a project pins at one commit
inside its own tree. The release archive carries its submodules as empty directories. Three of
them have no system form in the tree and are sources of the recipe at the commits the tag pins:
the project's own protobuf fork, `just_gtfs` and `fast_obj`. `build.sh` copies each into its
place under `3party/` before configure (see
[An empty submodule in a release archive](../../../../docs/kdos/05-developer/build-troubleshooting.md#an-empty-submodule-in-a-release-archive)).
A version bump has to take the new commit ids from the tag's submodule references into
`_protobuf`, `_gtfs` and `_fastobj`.

**Test data.** The install copies the whole `data/` directory, test data included. The package
drops `data/test_data` and `minsk-pass.mwm` with its source `minsk-pass.osm.bz2`, the small map
the routing and map tests load. No `countries.txt` names that map, and the offline library lists
every `.mwm` in the data directory as a map. The `[ -f … ]` check after it fails the build if the
512-pixel hicolor icon the desktop entry names is not installed.

**The file type of a map.** shared-mime-info, the database of file types, has no type for a
`.mwm` map. That would make one `application/octet-stream` and leave a file manager asking what
opens it. `build.sh` installs `kdos-organicmaps.xml`, which defines
`application/x-organicmaps-mwm` for `*.mwm`, and the desktop entry claims it, with
`Exec=OMaps %f`.

The program reads every map in its data directories and has no way to be handed one. Outside the
map-style designer build `main()` takes no file argument, and gflags leaves a path that is not a
flag in `argv` unread. Opening a map therefore starts Organic Maps on the world view.

**The window's name.** The program calls `setDesktopFileName("app.organicmaps.desktop")`, which
makes that its Wayland app_id, the name a window reports to the desktop. Upstream's entry is
replaced by one carrying the same name as `StartupWMClass`, so the panel ties the window to its
launcher.
