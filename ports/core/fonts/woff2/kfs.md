## About
WOFF2 is the font format of the web: a font file compressed with Brotli, a general-purpose
compression algorithm. woff2 is Google's reference implementation of it. The port installs:

- the `libwoff2dec` and `libwoff2enc` libraries, which decode and encode the format;
- `libwoff2common`, which both of them link;
- the `woff2_compress`, `woff2_decompress` and `woff2_info` tools.

In KDOS, [fontforge](#port-fontforge) links `libwoff2dec` and `libwoff2enc` to open and save WOFF2
fonts. FreeType reads WOFF2 by itself, through [brotli](#port-brotli), and WebKitGTK is built with
`-DUSE_WOFF2=OFF`, so neither needs this port.

## Flags
- `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` — Tells CMake to treat the project as written for CMake 3.5
  at least. Upstream's `CMakeLists.txt` declares `cmake_minimum_required(VERSION 2.8.6)`, and the
  tree's CMake 4 refuses a floor below 3.5. The flag raises the floor without a patch (see
  [An old CMake policy floor](../../../../docs/kdos/05-developer/build-troubleshooting.md#an-old-cmake-policy-floor)).
- `-DCMAKE_SKIP_RPATH=ON` — Write no `RPATH` into any library or tool. An `RPATH` is a list of
  directories stored inside a binary, which the loader searches for the shared libraries the
  binary needs. Upstream's `CMakeLists.txt` sets the install `RPATH` to `CMAKE_INSTALL_LIBDIR`
  whenever that is not one of the compiler's implicit directories. With the relative `lib` the
  comparison never matches, so every binary would carry the relative entry `lib`, searched from
  the caller's working directory. The package lint fails such an entry (see
  [What the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)).
- `-DBUILD_SHARED_LIBS=ON` — Build the three libraries shared, so that programs load them at run
  time and do not carry a copy of their own. On is upstream's default.

## Notes
In a shared build upstream installs only the libraries, not the three tools.
`install-executables.patch` changes that, so the tools are installed in every build.
