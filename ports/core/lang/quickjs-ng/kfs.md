## About
QuickJS-ng is a small JavaScript engine. [yt-dlp](#port-yt-dlp) runs YouTube's scripts in its `qjs`, which
`/etc/yt-dlp/config` names.

## Flags
- `-D QJS_BUILD_LIBC=ON` — Off, `qjs` links a `qjs-libc` library that is never installed, and does not start.

## Notes
yt-dlp knows this fork by the first line of `qjs --help`, `QuickJS-ng version …`. After a bump, check
that line. Without it YouTube has no playable formats.
