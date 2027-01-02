## About
[Qt WebEngine]{.idx} shows web pages in Qt 6 programs with Chromium's engine. The same build makes
[Qt PDF]{.idx}.

## Flags
- `-D_LARGEFILE64_SOURCE` — musl hides the `*64` names without it.
- `NINJAFLAGS="$MAKEFLAGS"` — limits Chromium's own ninja, whose jobs take 3 GB each.
- `-DFEATURE_webengine_system_ffmpeg=OFF` — the tree's FFmpeg lacks a function it needs.
- `-DFEATURE_webengine_system_libvpx=OFF` — VA-API needs the bundled libvpx.
- `-DFEATURE_webengine_system_libxml=OFF` — Chromium uses an older libxml2 API.
- `-DFEATURE_webengine_build_gn=ON` — Qt refuses the version of the [gn](#port-gn) port.
- `-DFEATURE_webengine_proprietary_codecs=ON` — play H.264 and H.265.

## Patches
- `0001-Enable-building-on-musl.patch` — allows musl.
- `0004-qt-musl-resolve.patch` — adapts the resolver code.
- `0005-qtwebengine-missing-include.patch` — includes `<time.h>`.
- `0006-no-execinfo.patch` — no stack traces.
- `0007-musl-sandbox.patch` — lets the sandbox accept musl's threads.
- `0008-missing-includes.patch` — adds two headers.
- `gcc13.patch` — includes `<cstdint>`.
- `gn-cstdint.patch` — the same for GN.
- `gn-ldflags.patch` — links GN with the tree's flags.
- `no-sandbox-settls.patch` — avoids a `clone()` musl refuses.
- `systypes.patch` — includes `<sys/types.h>`.
- `fstatat-32bit.patch` — undefines musl's `fstatat64` macro.
- `devtools-frontend-compress_files.patch` — compresses one file at a time, to save memory.
- `no-simd-fallback-fix.patch` — corrects a function x86-64 does not compile.
- `sandbox-path-max.patch` — includes `<limits.h>`.

## Notes
`_chromium` is newer than the release tag's commit and holds later security fixes.
[`kdos cve`](../../../../docs/kdos/04-programs/kdos-command.md#kdos-cve) reads the port as fixed only
while `_chromium` is the commit Alpine's newest revision builds. Compare them at every bump.

The `test` lines stop a build that compiled Chromium's own zlib or minizip.
