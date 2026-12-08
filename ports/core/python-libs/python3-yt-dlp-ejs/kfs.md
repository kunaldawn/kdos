## About

yt-dlp-ejs is yt-dlp's External JavaScript. Before YouTube's player hands out a stream address it
sets two puzzles, the signature challenge and the `n` challenge, and these are the scripts that
solve them. [yt-dlp](#port-yt-dlp), the video downloader, loads the scripts from this Python
package and runs them in a JavaScript engine. In KDOS that engine is
[quickjs-ng](#port-quickjs-ng)'s `qjs`, named by `--js-runtimes quickjs` in `/etc/yt-dlp/config`.

Without the scripts yt-dlp lists no playable format for most YouTube videos. Haruna, mpv and
PlasmaTube play YouTube through the `yt-dlp` command, so they would play nothing.

AudioTube is the exception. It calls yt-dlp as a Python module, which reads no configuration file
and so looks only for Deno, another JavaScript runtime; see
[Known gaps](../../../../docs/kdos/06-reference/known-gaps.md#audiotube-cannot-solve-youtubes-javascript-challenges).

## Notes

The package is two minified bundles, `core.min.js` and `lib.min.js`, and four small Python
files. One of them, `yt_dlp_ejs/yt/solver/__init__.py`, reads the bundles; the others hold the
version or are empty. Minified JavaScript has had its spacing and long names squeezed out to
make the file smaller. The bundles are built JavaScript (see
[What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source)).
Upstream's sdist, its source archive, holds the TypeScript they are made from, and its build hook
runs `npm ci` and rollup over an npm dependency tree. npm is a package manager for JavaScript
and rollup is a tool that joins many scripts into one bundle.

Rollup 4 parses with a native module compiled in Rust, which is fetched from npm for the build
host's processor and C library. A rebuild here would therefore run a prebuilt host binary to
produce the same files. So the port installs upstream's PyPI wheel, a ready-to-install Python
package, which carries the bundles upstream built. It does so with `pip3 install --no-index` from
the wheel file itself.

A wheel has no top directory for kpkg to look in, so kpkg copies no licence text from it. The
wheel keeps its one text, the Unlicense, at `yt_dlp_ejs-0.8.0.dist-info/licenses/LICENSE`, and
pip installs it there under `site-packages`. `build.sh` copies that file to
`/usr/share/licenses/python3-yt-dlp-ejs/LICENSE`.

`lib.min.js` bundles two libraries under other licences: meriyah (ISC) and astring (MIT). Their
copyright lines and licence texts are the comment that opens the file, its first 51 lines, and
the wheel holds them nowhere else. `build.sh` copies those lines to `NOTICE` beside `LICENSE`. A
new version that bundles other libraries changes the length of that comment, and the `head -n 51`
in `build.sh` has to follow it, or `NOTICE` loses a text or gains a line of code.

yt-dlp pins this package to one version (`yt-dlp-ejs==0.8.0` in its `pyproject.toml`). A yt-dlp
release that moves the pin needs this port at the new version in the same change. To see which
solver version yt-dlp loaded, run it with `-v`; it logs a line such as
`Using challenge solver core script v0.8.0 (source: python package…)`.
