## About

Organic Maps is an offline map from OpenStreetMap data, with search and routing. The package has the
world at low zoom; its downloader fetches detailed regions.

## Flags

- `-DWITH_SYSTEM_PROVIDED_3PARTY=ON` — Uses the ports, not the copies under `3party/`.
- `-DSKIP_TESTS=ON`, `-DSKIP_TOOLS=ON` — Builds neither.
- `-DCMAKE_EXE_LINKER_FLAGS_RELEASE="$LDFLAGS"` — Upstream overwrites the linker flags to choose
  `lld` or `gold`; this puts the tree's back.

## Patches

- `libs-hack.patch` — Leaves out the bundled glaze, glfw and imgui.
- `no-dev-sandbox.patch` — Leaves out the developer's rendering program.
- `no-macdeployqt.patch` — Removes a macOS packaging step that fails elsewhere.
- `use-internal-protobuf.patch` — Builds the project's protobuf fork with system libraries too; `libs/indexer` links it.
- `version-from-environment.patch` — Reads the version from `OM_VERSION_DATE` and `OM_VERSION_COUNT`. Without git, upstream uses the build date.
- `skip-search-test-support.patch` — Skips two libraries that do not link without the tests or tools.

## Notes

On a bump, set `_protobuf`, `_gtfs` and `_fastobj` to the commits the new tag's submodules name. The
archive carries those directories
[empty](../../../../docs/kdos/05-developer/build-troubleshooting.md#an-empty-submodule-in-a-release-archive).

`build.sh` removes the test data, because the map library would list `minsk-pass.mwm` as a region.

`OMaps` takes no file argument: opening an `.mwm` starts it on the world view.
