## About

yt-dlp-ejs holds the scripts [yt-dlp](#port-yt-dlp) runs in [quickjs-ng](#port-quickjs-ng) to solve
YouTube's puzzles. Without them most videos have no playable format.

## Notes

yt-dlp accepts exactly one version, the `yt-dlp-ejs==` pin in its `pyproject.toml`. Bump the two
together.

The port installs upstream's wheel, because building the scripts needs the npm tree.

`NOTICE` is the first 50 lines of `lib.min.js`, the licences of the libraries inside it. Look at that
comment after a bump, and change `head -n 50` when its length changed.
