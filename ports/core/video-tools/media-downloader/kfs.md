## About
[Media Downloader]{.idx} is a window over [yt-dlp](#port-yt-dlp): paste an address, list the formats the
site offers, and download one file, a batch or a whole playlist.

## Notes
- **It runs the installed programs**, which is why yt-dlp, [ffmpeg](#port-ffmpeg),
  [quickjs-ng](#port-quickjs-ng) and [aria2](#port-aria2) are in `runtime =`. Upstream's default fetches
  yt-dlp and a JavaScript runtime from GitHub at the first start.
- **The Configure page can still choose that mode.** The deno it downloads is a glibc program and does
  not run here.
- **When a site stops working, update yt-dlp**, not this port.
