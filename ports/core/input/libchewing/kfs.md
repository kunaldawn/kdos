## About

The conversion engine under [fcitx5-chewing](#port-fcitx5-chewing), for Traditional Chinese typed by
Zhuyin. It is written in Rust with a C interface.

## Flags

- `-D COMPRESS_MANS=OFF` — A compressed page would carry the time of the build.
- `-D USE_SYSTEM_CHEWING_CLI=OFF` — Compile the dictionaries with the tool of this build.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Corrosion=ON` — Without the [corrosion](#port-corrosion) port, the
  build tries to clone it.
- `-D WITH_SQLITE3=ON` — Keep the user's phrases in SQLite.

## Notes

- **The `readelf` line** checks that the library links the [sqlite](#port-sqlite) port. Without
  `LIBSQLITE3_SYS_USE_PKG_CONFIG=1`, a Rust crate compiles its own copy.
- **The vendor bundle** must be unpacked at the top of the source, where `cargo` finds its
  configuration from the build directory.
- **`CARGO_PROFILE_RELEASE_DEBUG=false`** turns off the debug information that upstream's profile
  asks for.
