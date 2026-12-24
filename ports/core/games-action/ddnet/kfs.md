## About

[DDNet]{.idx} (DDraceNetwork) is a cooperative online racing game built on Teeworlds. Teams of
players work through maps together using the hook, hammer and weapons. This port builds three
things: the client `DDNet`, the server `DDNet-Server`, and upstream's map and demo tools, which
install under `/usr/lib/ddnet`. Part of the engine is written in Rust. CMake therefore drives a
build with cargo, Rust's build tool, alongside the C++, and cargo takes its crates (Rust
libraries) from a vendored bundle, an archive of them that `ports/fetch` makes.

## Flags

- `-DPREFER_BUNDLED_LIBS=OFF` — search the system's libraries before the prebuilt copies upstream
  keeps in `ddnet-libs`, a directory the release tarball carries empty. With it on, every find
  module (the CMake script that locates one library) searches `ddnet-libs` first. This is
  upstream's default on Linux; the recipe states it explicitly.
- `-DDOWNLOAD_GTEST=OFF` — do not download GoogleTest, a unit-testing library, at configure time
  for the unit tests. A build with no network cannot download it, and upstream's default on Linux
  is off too.
- `-DAUTOUPDATE=OFF` — with `-DINFORM_UPDATE=OFF`: no self-updater and no notice of a new version.
  Upstream's default for `INFORM_UPDATE` is on, which shows a newer version in the start menu with
  a button that opens the download page on `ddnet.org`.
- `-DSTEAM=OFF` — with `-DDISCORD=OFF` and `-DDISCORD_DYNAMIC=OFF`: no Steam release build and no
  Discord rich presence, which links Discord's prebuilt `discord_game_sdk` library. All three are
  upstream's defaults; the recipe states them explicitly.
- `-DMYSQL=OFF` — the server keeps its ranks in SQLite only, without the MySQL backend. This is
  upstream's default; the recipe states it explicitly.
- `-DWEBSOCKETS=ON` — let the server and client speak `ws://` addresses as well as UDP, through
  [libwebsockets](#port-libwebsockets). Upstream's default is off. With it on, the configure step
  stops with an error when libwebsockets is missing.
- `-DANTIBOT=OFF` — no support in the server for loading a dynamic anti-cheat library, which
  upstream does not provide. This is upstream's default; the recipe states it explicitly.
- `-DUPNP=ON` — let a server the player hosts open its port on the router through UPnP, with
  [miniupnpc](#port-miniupnpc). Upstream's default is off. With it on, the configure step stops
  with an error when miniupnpc is missing.
- `-DVIDEORECORDER=ON` — record demos to video through [ffmpeg](#port-ffmpeg). This is upstream's
  default; the recipe states it explicitly.
- `-DVULKAN=ON` — build the Vulkan renderer beside the OpenGL one. Its shaders are compiled at build
  time with `glslangValidator` from [glslang](#port-glslang) and optimised with `spirv-opt` from
  [spirv-tools](#port-spirv-tools). A missing `glslangValidator` or `spirv-opt` stops the
  configure. This is upstream's default on Linux; the recipe states it explicitly.
- `-DCLIENT=ON` — with `-DSERVER=ON` and `-DTOOLS=ON`: build the client, the server and the tools.
  All three are upstream's defaults; the recipe states them explicitly.
- `-DIPO=OFF` — no interprocedural (link-time) optimisation, in which the compiler optimises
  across source files when the program is linked. This is upstream's default; the recipe states it
  explicitly.
- `-DDEV=OFF` — a packaging build: upstream generates what packaging needs, strips absolute paths
  from debug information, and leaves out the extra assertions of a development build. This is
  upstream's default; the recipe states it explicitly.
- `-DPRECOMPILE_HEADERS=ON` — precompile the commonly used headers, which only shortens the build.
  This is upstream's default; the recipe states it explicitly.
- `-DSECURITY_COMPILER_FLAGS=ON` — let upstream add its hardening flags, such as
  `-fstack-protector-strong` and `-D_FORTIFY_SOURCE=2`, when the compiler supports them. Hardening
  flags make the compiler add checks that catch some memory errors. This is upstream's default;
  the recipe states it explicitly.

## Notes

The crates are vendored (`vendoring = rust`). The bundle `ddnet-vendor-<version>.tar.xz` holds
`vendor/`, `Cargo.lock` and a `.cargo/config.toml` that replaces crates.io, the online crate
registry, with the `vendor` directory. `ports/fetch` makes the bundle, and it is held to its
`sha256 =` line like any other source (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

Where the bundle is unpacked matters. CMake runs `cargo build --locked` with the `build`
directory as its working directory, and cargo finds its configuration by walking up from there.
`build.sh` therefore unpacks the bundle at the top of the source tree, one level above `build`
([Where the bundle goes](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes)).

The `CARGO_HOME`, `CARGO_NET_OFFLINE` and `RUSTFLAGS` lines are the
[rust build shape](../../../../docs/kdos/05-developer/writing-ports.md#rust)'s. Without
`-crt-static` the Rust half would link statically against musl, the system's C library.

`build.sh` removes upstream's `ddnet.desktop` and writes its own, which adds
`StartupWMClass=DDNet`. A desktop entry is the file that lists a program in the application menu,
and this key tells the desktop which window belongs to it. The window's Wayland app id, the name
it reports to the compositor, is SDL's default: the executable's name, `DDNet`. Both entries claim
the `ddnet:` URL scheme, a link to a server address that the client connects to.
