## About

[ioquake3]{.idx} is the maintained Quake III Arena engine: the client `ioquake3` and the server
`ioq3ded`. The game data is not free. Copy the `.pk3` files of your own copy into
`~/.local/share/Quake3/baseq3`, or into the older `~/.q3a/baseq3`.

## Flags

- `-DCMAKE_INSTALL_PREFIX=/usr/lib/ioquake3` — keep the programs, renderers and game modules in one
  directory.
- `-DPRODUCT_VERSION=$version` — the source is a commit, `_commit`, and would report only the last
  release number.
- `-DUSE_FREETYPE=ON` — render text with [freetype2](#port-freetype2); off by default.
- `-DUSE_INTERNAL_LIBS=OFF` — with the six beside it, link the tree's libraries and not the copies
  in `code/thirdparty/`.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_CURL=ON`, `-DCMAKE_REQUIRE_FIND_PACKAGE_OpenAL=ON` — stop when one
  is missing, instead of using the bundled headers.
- `-DCURL_NO_CURL_CMAKE=ON` — do not look for a `CURLConfig.cmake`, which the tree's curl does not
  install; as the lookup is required, configure would stop.

## Notes

- The engine loads its renderers and modules from the directory of the path it was started by. So
  `/usr/bin/ioquake3` and `/usr/bin/ioq3ded` must stay scripts; a link would make it look in
  `/usr/bin`.
- Upstream installs no icon and no desktop entry. `build.sh` makes both, the icon with
  `rsvg-convert`.
