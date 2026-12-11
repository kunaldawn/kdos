## About

[Warzone 2100]{.idx} is a real-time strategy game set after a nuclear war. You build a base,
research a large technology tree and design your own units. You can play campaigns, skirmishes
against the computer or multiplayer.

The game renders through OpenGL or Vulkan, two programming interfaces for 3D graphics, on SDL3,
a library that gives a game its window and input. Its texture packages are encoded during
the build from the PNGs in the source.

## Flags

The first flag goes to the linker, the tool that joins compiled code into the program. The rest
are options to CMake, the build tool Warzone 2100 uses. Its first step, configure, looks for the
libraries the program can use and decides what to build.

- `-Wl,--strip-debug` — appended to `LDFLAGS`. Debug information is extra data a debugger reads,
  and KDOS packages do not carry it. On GCC and Clang upstream appends `-g` to
  `CMAKE_CXX_FLAGS_RELEASE`, after the tree's flags, so every object carries debug information.
  With this flag the linker drops it from the program (see the
  [rule on debug information](../../../../docs/kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh)).
- `-DWZ_SKIP_ELF_SEPARATE_DEBUG=ON` — skips upstream's post-build step that copies the debug
  information into a separate `.debug` file and links it to the program with a debug link.
- `-DWZ_DISTRIBUTOR=KDOS` — sets the distributor name that is compiled in and reported with the
  build's properties. Upstream's default is `UNKNOWN`.
- `-DWZ_ENABLE_WARNINGS=OFF` — together with `-DWZ_ENABLE_WARNINGS_AS_ERRORS=OFF`, asks for no
  additional warnings and says that warnings are not errors. Upstream's default for the second
  is `ON`, so a warning a newer compiler adds would otherwise stop the build.
- `-DWZ_ENABLE_BASIS_UNIVERSAL=ON` — together with `-DWZ_INCLUDE_TERRAIN_HIGH=ON` and
  `-DWZ_DOWNLOAD_PREBUILT_PACKAGES=OFF`, does three things. It supports Basis Universal
  compressed textures. It includes the high-quality terrain texture pack. And it encodes that
  pack here from its PNGs in `data/`, as every other texture package is, rather than downloading
  upstream's prebuilt `high.wz`. The encoder is `basisu`, which configure builds from `3rdparty/`
  when none is installed. The encode is slow, and it needs no network.
- `-DWZ_DISABLE_FETCHCONTENT_GIT_CLONE=ON` — never clones the Vulkan headers from git when the
  system's are missing or too old. With
  `-DCMAKE_REQUIRE_FIND_PACKAGE_VulkanHeaders=ON`, the [vulkan-headers](#port-vulkan-headers)
  lookup is required instead, so a missing one fails the configure.
- `-DWZ_ENABLE_BACKEND_VULKAN=ON` — builds the Vulkan renderer beside the OpenGL one. Its
  shaders, the small programs that run on the graphics card, are compiled with
  [shaderc](#port-shaderc). This is upstream's default on Linux, named.
- `-DWZ_USE_SYSTEM_LIBJPEG_TURBO=ON` — links the tree's [libjpeg-turbo](#port-libjpeg-turbo).
  Upstream defaults to its bundled copy, because some distributions' CMake files for the library
  do not work.
- `-DWZ_FORCE_MINIMAL_OPUSFILE=ON` — makes a minimal build of the bundled Opusfile without HTTP
  stream support, which upstream says the game does not need. This is upstream's default, named.
- `-DWZ_DEBUG_GFX_API_LEAKS=OFF` — turns off the debugging of graphics-API object leaks, which
  upstream turns on by default.
- `-DENABLE_GNS_NETWORK_BACKEND=ON` — builds the GameNetworkingSockets network backend from
  `3rdparty/`, on [protobuf](#port-protobuf). This is upstream's default, named.
- `-DENABLE_DISCORD=OFF` — together with `-DWZ_BUILD_SENTRY=OFF`, leaves out the Discord presence
  and the Sentry crash uploader. Both are upstream's defaults, named.
- `-DENABLE_NLS=OFF` — compiles no translations, so the game is English only, like the rest of
  the system. Upstream's default is `ON`.
- `-DENABLE_DOCS=ON` — generates the manual with [asciidoctor](#port-asciidoctor). This is
  upstream's default; without Asciidoctor or `a2x` it skips the documentation with only a
  warning.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_Fribidi=ON` — together with the same switch for `Miniupnpc`,
  makes each lookup required. Upstream finds two libraries as optional:
  [fribidi](#port-fribidi), for right-to-left text, and [miniupnpc](#port-miniupnpc), for opening
  a hosted game's port on the router. A missing fribidi builds the game without it. A missing
  miniupnpc builds the copy in `lib/netplay/3rdparty/` into the program instead.

## Patches

- `no-update-check.patch` — In `src/updatemanager.cpp`, removes the two threads that `WzInfoManager::initialize()` starts to fetch update information and driver compatibility data from `data.wz2100.net` (with a GitHub mirror as fallback). In their place it sets the compatibility check's result to unsuccessful, the same result the game sets when that fetch fails, so whatever waits on that result is released.
- `vulkan-colorspace.patch` — In `lib/ivis_opengl/gfx_api_vk.cpp`, names the sRGB colour space `vk::ColorSpaceKHR::eSrgbNonlinear` instead of `eVkColorspaceSrgbNonlinear`, an alias that the tree's Vulkan-Hpp headers do not carry.

## Notes

**The hosting scripts are removed.** `build.sh` removes
`/usr/share/doc/warzone2100/hosting/linux_scripts`, the sample scripts for running a dedicated
host. They include a systemd unit, `wz2100host_sample.service`, and KDOS has no systemd.

**The icon and the desktop entry.** Upstream installs its icon loose in `/usr/share/icons`, which
no icon lookup reads. `build.sh` therefore removes it and installs `icons/warzone2100.large.png`
into hicolor, the icon theme every lookup falls back to, instead. It also writes its own desktop
entry, the `.desktop` file that puts a program in the application menu, over upstream's. The new
entry has `StartupWMClass=warzone2100`. That value is the window's Wayland app id, the name the
window reports to the desktop, and it is the program's name.

**The campaign videos are not shipped.** They are upstream's separate `sequences.wz`, hundreds of
megabytes in its standard-quality set. `-DWZ_INCLUDE_VIDEOS` would download it at build time, and
the build leaves that option at its default `OFF`. The campaigns play without the briefing
videos, and the game says on the Campaign screen that they are missing.

To add them, download upstream's `sequences.wz` (from its `wz-sequences` releases) and copy it
into `/usr/share/warzone2100/` beside the other data packages, where `WZ_INCLUDE_VIDEOS` would
have installed it.
