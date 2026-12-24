## About

[ioquake3]{.idx} is the maintained id Tech 3 engine: the Quake III Arena engine carried forward
with SDL, OpenAL, VoIP, HTTP downloads and current renderers. You use it to play Quake III Arena
on a current system. It installs the client `ioquake3`, the dedicated server `ioq3ded`, both
renderers and the game modules.

The port builds from a commit of upstream's repository, not from a release. The `_commit` helper
in the recipe names the commit, and the port's version is the last release number followed by a
date.

The game data is not free and is not shipped. A player copies `pak0.pk3` and the point-release
paks from their own Quake III Arena into `baseq3` under the engine's data directory,
`${XDG_DATA_HOME:-~/.local/share}/Quake3/baseq3`.

The desktop entry's comment names `~/.q3a/baseq3`, the engine's older location, which still works.
When `~/.q3a` exists and `~/.config/Quake3` does not, the engine offers once to copy its contents
into the XDG directories, and keeps using `~/.q3a` if the player declines.

## Flags

- `-DCMAKE_INSTALL_PREFIX=/usr/lib/ioquake3` — install the engine's whole tree (programs,
  renderers and game modules together) under `/usr/lib/ioquake3` instead of `/usr`. The engine
  takes its own directory from `argv[0]`, the path it was started by, and loads the renderers and
  the game modules from there.
- `-DPRODUCT_VERSION=$version` — the version the engine reports. Left unset, upstream takes the
  project's version and, in a git checkout that is not on a release tag, appends `_g` and the short
  commit hash. An unpacked archive has no repository, so without the flag the snapshot would report
  only the release number.
- `-DBUILD_CLIENT=ON` — with `-DBUILD_SERVER=ON`, `-DBUILD_RENDERER_GL1=ON`,
  `-DBUILD_RENDERER_GL2=ON`, `-DBUILD_GAME_LIBRARIES=ON` and `-DBUILD_GAME_QVMS=ON`: build the
  client, the dedicated server, the OpenGL 1 and OpenGL 2 renderers, and the game modules both as
  native libraries and as QVM bytecode, the engine's own portable program format. All are
  upstream's defaults, stated explicitly ("named", in the bullets below).
- `-DBUILD_STANDALONE=OFF` — build the engine for Quake III Arena itself, not for a standalone
  game on the engine. Upstream's default, named.
- `-DUSE_RENDERER_DLOPEN=ON` — load the renderer as a separate library at run time, so the player
  can switch between them. Upstream's default, named.
- `-DUSE_OPENAL=ON` — with `-DUSE_OPENAL_DLOPEN=ON`: play sound through OpenAL, loaded at run time
  from [openal-soft](#port-openal-soft). Upstream's defaults, named.
- `-DUSE_HTTP=ON` — download the files a server's game needs over HTTP, through
  [curl](#port-curl). Upstream's default, named.
- `-DUSE_CODEC_VORBIS=ON` — with `-DUSE_CODEC_OPUS=ON`, `-DUSE_VOIP=ON` and `-DUSE_MUMBLE=ON`:
  Ogg Vorbis and Opus audio, in-game voice chat, and Mumble's positional-audio link. All are
  upstream's defaults, named.
- `-DUSE_FREETYPE=ON` — render text with [freetype2](#port-freetype2). Upstream's default is off.
- `-DUSE_INTERNAL_LIBS=OFF` — with `-DUSE_INTERNAL_SDL=OFF`, `-DUSE_INTERNAL_ZLIB=OFF`,
  `-DUSE_INTERNAL_JPEG=OFF`, `-DUSE_INTERNAL_OGG=OFF`, `-DUSE_INTERNAL_VORBIS=OFF` and
  `-DUSE_INTERNAL_OPUS=OFF`: link the tree's SDL2, zlib, libjpeg, Ogg, Vorbis and Opus, not the
  copies in `code/thirdparty/`. Each per-library switch defaults to `USE_INTERNAL_LIBS`, which
  is on upstream.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_CURL=ON` — with `-DCMAKE_REQUIRE_FIND_PACKAGE_OpenAL=ON`: make the
  cURL and OpenAL lookups required. Upstream looks for each `QUIET` and, when it is missing, falls
  back to the headers bundled in `code/thirdparty/`. The build would then succeed without the
  system's library.
- `-DCURL_NO_CURL_CMAKE=ON` — keep CMake's FindCURL from first looking for a `CURLConfig.cmake`,
  which the tree's curl does not install. With the lookup required, that search would itself fail
  the configure (see
  [A graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)).

## Notes

The engine finds its renderers and modules beside the path it was started by. For that reason
`/usr/bin/ioquake3` and `/usr/bin/ioq3ded` are small scripts that start the programs by their full
paths under `/usr/lib/ioquake3`. A symbolic link would leave the engine looking in `/usr/bin`.

Upstream installs no icon and no desktop entry, the file that puts a program in the application
menu (see
[Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)).
`build.sh` therefore renders a 256-pixel PNG from upstream's `misc/quake3.svg` with `rsvg-convert`
from [librsvg](#port-librsvg) and writes the desktop entry. The window's Wayland app id, the
identifier the desktop uses to match a window to its entry, is the executable's name, `ioquake3`.
