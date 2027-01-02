## About
[SDRangel]{.idx} receives, sends and analyses radio signals with a software-defined radio. Every
radio and decoder is a plugin under `/usr/lib/sdrangel/plugins`. `sdrangel` has a window.
`sdrangelsrv` has none, and other programs control it over HTTP.

## Flags
- `-DFLATBUFFERS_LOCALE_INDEPENDENT=0` — musl has no `strtoll_l`, which the headers of
  [libsigmf](#port-libsigmf) would use.
- `-DARCH_OPT=$_march` — Build for any processor of the architecture. The default, `native`, fits
  only the build machine's.
- `-DENABLE_EXTERNAL_LIBRARIES=OFF` — Use the ports. The default downloads libraries.
- `-DBUILD_MCP_BRIDGE=OFF`, `-DBUILD_MCP_BUNDLE=OFF` — Both are on by default, and the bundle puts
  loose files in `/usr/bin`.
- `-DCSPICE_INCLUDE_DIR=/usr/include/cspice` — The bundled search does not look there.
- `-DAPT_FOUND=ON` — With the two paths after it, builds the APT decoder. The search sets a variable
  of another name, so the decoder would be left out.
- `-DCM256CC_DIR=/usr` — Find [cm256cc](#port-cm256cc) by path. Its `.pc` file states too low a
  version.
- `-DCMAKE_DISABLE_FIND_PACKAGE_Qt6WebEngineCore=ON` — With the two like it, leaves out the 3D map
  and the sky map.
- `-DENABLE_CCACHE=OFF` — The build environment already sets a compiler cache.

## Notes
The configure step drops a plugin whose library is missing, and only prints a message. The checks at
the end of `build.sh` catch that, so add one for each new library.

The four remote plugins need SSE3 or NEON, so an x86-64 build has none.

The ACARS decoder needs libacars, which is not a port.
