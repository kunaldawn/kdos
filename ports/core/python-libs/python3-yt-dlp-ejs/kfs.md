## About

yt-dlp-ejs is yt-dlp's External JavaScript: the scripts that solve the signature and `n`
challenges YouTube's player sets before it hands out a stream address. [yt-dlp](#port-yt-dlp)
loads them from this Python package and runs them in a JavaScript engine, here
[quickjs-ng](#port-quickjs-ng)'s `qjs`, named by `--js-runtimes quickjs` in `/etc/yt-dlp/config`.
Without them yt-dlp lists no playable format for most YouTube videos, and Haruna, mpv and
PlasmaTube, which play YouTube through the `yt-dlp` command, play nothing. AudioTube calls yt-dlp
as a Python module, which reads no configuration file and so looks only for Deno; see
[Known gaps](../../../../docs/kdos/06-reference/known-gaps.md#audiotube-cannot-solve-youtubes-javascript-challenges).

## Notes

The package is two minified bundles, `core.min.js` and `lib.min.js`, and three small Python
modules that read them. The bundles are built JavaScript (see
[What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source)):
upstream's sdist holds the TypeScript, and its build hook runs `npm ci` and rollup over an npm
dependency tree. Rollup 4 parses with a native module compiled in Rust and fetched from npm for
the build host's processor and C library, so a rebuild here would run a prebuilt host binary to
produce the same files. The port installs upstream's PyPI wheel, which carries the bundles
upstream built, with `pip3 install --no-index` from the wheel file itself.

yt-dlp pins this package to one version (`yt-dlp-ejs==0.8.0` in its `pyproject.toml`), and a
yt-dlp release that moves the pin needs this port at the new version in the same change. yt-dlp
logs the solver version it loaded with `-v` (`Using challenge solver core script v0.8.0 (source:
python package…)`).
