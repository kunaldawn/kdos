## About

QuickJS-ng is a small JavaScript engine that runs ES2023 from a single library: `qjs` runs a
script, `qjsc` compiles one into C, and `libqjs` embeds the engine. It is the community fork of
Fabrice Bellard's QuickJS. KDOS carries it for [yt-dlp](#port-yt-dlp): YouTube hides its stream
addresses behind JavaScript challenges, and yt-dlp solves them by running the scripts of
[python3-yt-dlp-ejs](#port-python3-yt-dlp-ejs) in `qjs`, which `/etc/yt-dlp/config` names with
`--js-runtimes quickjs`.

## Flags

- `-D BUILD_SHARED_LIBS=ON` — `libqjs.so.0` instead of the default static archive, so `qjs`,
  `qjsc` and any later consumer share one copy of the engine.
- `-D QJS_BUILD_LIBC=ON` — Builds the `std` and `os` modules into `libqjs`. Off, they are a
  separate `qjs-libc` library, which a shared build links into `qjs` and the install never
  copies, so the installed `qjs` would not start.
- `-D QJS_BUILD_EXAMPLES=OFF` — No example programs.
- `-D CMAKE_SKIP_INSTALL_RPATH=ON` — `qjs` finds `libqjs` in `/usr/lib` without an `RPATH`.

## Notes

yt-dlp tells the fork from Bellard's QuickJS by the first line of `qjs --help`,
`QuickJS-ng version 0.18.0`, and accepts any QuickJS-ng release; a rename of that banner would
leave yt-dlp with no JavaScript runtime and YouTube with no playable formats. The install also
copies upstream's example sources into the documentation directory, which `build.sh` removes.
