## About

QuickJS-ng is a small JavaScript engine, the software that runs programs written in JavaScript. It
runs ES2023, the 2023 edition of the JavaScript standard, from a single library. It comes in three
parts: `qjs` runs a script, `qjsc` compiles one into C, and `libqjs` embeds the engine in another
program. It is the community fork of Fabrice Bellard's QuickJS.

KDOS carries it for [yt-dlp](#port-yt-dlp). YouTube hides its stream addresses behind JavaScript
challenges, and yt-dlp solves them by running the scripts of
[python3-yt-dlp-ejs](#port-python3-yt-dlp-ejs) in `qjs`. `/etc/yt-dlp/config` names `qjs` for
this with `--js-runtimes quickjs`.

## Flags

- `-D BUILD_SHARED_LIBS=ON` — Builds the shared library `libqjs.so.0` instead of the default
  static archive, so `qjs`, `qjsc` and any later consumer share one copy of the engine.
- `-D QJS_BUILD_LIBC=ON` — Builds the `std` and `os` modules into `libqjs`. With this off, they
  are a separate `qjs-libc` library. A shared build links that library into `qjs`, but the install
  never copies it, so the installed `qjs` would not start.
- `-D QJS_BUILD_EXAMPLES=OFF` — Builds no example programs.
- `-D CMAKE_SKIP_INSTALL_RPATH=ON` — Installs `qjs` without an `RPATH`, a library search path
  recorded inside a program. `qjs` finds `libqjs` in `/usr/lib` without one.

## Notes

yt-dlp tells the fork from Bellard's QuickJS by the first line of `qjs --help`,
`QuickJS-ng version 0.18.0`, and accepts any QuickJS-ng release. If that banner were renamed,
yt-dlp would have no JavaScript runtime and YouTube would have no playable formats.

The install also copies upstream's example sources into the documentation directory. `build.sh`
removes them.
