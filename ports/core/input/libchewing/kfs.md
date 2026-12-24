## About

Chewing is the intelligent Zhuyin (Bopomofo) input method for Traditional Chinese: it reads
whole phrases from the phonetic keys typed and picks characters from context, learning the
user's choices in an SQLite database. The engine is written in Rust, with the C library
`libchewing.so` as its interface; [fcitx5-chewing](#port-fcitx5-chewing) is its front end here.
The package carries the compiled dictionaries in `/usr/share/libchewing` and `chewing-cli`,
which builds and dumps them.

## Flags

- `-D BUILD_SHARED_LIBS=ON` — `libchewing.so`, upstream's default, named.
- `-D BUILD_TESTING=OFF` — no tests.
- `-D BUILD_DATA=ON` — compiles the dictionaries with the `chewing-cli` the same build makes.
- `-D BUILD_DOC=ON` — installs the `chewing-cli` manual pages.
- `-D BUILD_INFO=OFF` — no Info manual.
- `-D COMPRESS_MANS=OFF` — the pages are installed as they are; compressed, each would carry
  the time of the build in its gzip header.
- `-D WITH_SQLITE3=ON` — user phrases in SQLite, linked from the [sqlite](#port-sqlite) port
  rather than the copy the `rusqlite` crate can compile in; the `readelf` line after the install
  stops the build when the library does not link it.
- `-D USE_SYSTEM_CHEWING_CLI=OFF` — the dictionaries are compiled by the `chewing-cli` this build
  makes, not one found on the `PATH`.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Corrosion=ON` — Corrosion from the [corrosion](#port-corrosion)
  port; without it the build would try to clone Corrosion with Git.

## Notes

Corrosion runs `cargo` for the Rust half from CMake's build directory, which is inside the source
tree, so the vendor bundle is unpacked at the top of the tree, where cargo finds its
`.cargo/config.toml` walking up. Upstream's release profile turns on debug information;
`CARGO_PROFILE_RELEASE_DEBUG=false` turns it off. kpkg does not unpack a `.tar.zst`, so
`build.sh` unpacks the source archive itself.
