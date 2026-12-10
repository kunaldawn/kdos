## About

librime is the Rime input method engine: a schema, a YAML file, describes how keys become a
spelling, which dictionary the spelling is looked up in and how candidates are filtered, so the
one engine types pinyin, Zhuyin, Cangjie, stroke and dozens of community schemas.
[fcitx5-rime](#port-fcitx5-rime) is its front end here, and [rime-data](#port-rime-data) the
schemas it starts with. Dictionaries compile to [marisa](#port-marisa) tries, user dictionaries
live in [leveldb](#port-leveldb), and [opencc](#port-opencc) converts between Traditional and
Simplified characters. The tools `rime_deployer`, `rime_dict_manager`, `rime_patch` and
`rime_table_decompiler` come with it.

## Flags

- `-D BUILD_TEST=OFF` — no tests, which would need [gtest](#port-gtest).
- `-D BUILD_DATA=OFF` — upstream's minimal data set stays out; the schemas are
  [rime-data](#port-rime-data)'s.
- `-D BUILD_SAMPLE=OFF` — no sample plug-in.
- `-D BUILD_MERGED_PLUGINS=OFF` — no plug-ins are built into the library; the tarball carries
  none.
- `-D ENABLE_EXTERNAL_PLUGINS=OFF` — the library loads no plug-in from a directory.
- `-D ENABLE_LOGGING=ON` — logging through spdlog, named. fcitx5-rime sends it to standard error,
  which lands in the session log.
- `-D CMAKE_PROJECT_rime_INCLUDE` — runs `find_package(spdlog REQUIRED CONFIG)` inside the
  project, from a one-line file `build.sh` writes, so the [spdlog](#port-spdlog) port's
  `spdlog::spdlog` target exists before librime looks for it. librime takes spdlog from its
  `deps/spdlog` submodule, which the release tarball carries empty, unless that target is
  already defined; with it, the library links the shared `libspdlog.so` instead of a static copy
  of its own, and the `readelf` line after the install stops the build when it does not.

## Notes

`src/rime/key_table.h` includes `X11/keysym.h` for the key names a schema writes, so
[xorgproto](#port-xorgproto), headers only, is a build dependency; nothing of X is linked.
