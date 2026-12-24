## About

chess-tui is a chess game drawn in a terminal, written in Rust. You can play against:

- a second player at the same keyboard;
- a second player over TCP, that is, over a network connection;
- any UCI chess engine, a chess-playing program that speaks the Universal Chess Interface;
- an opponent on Lichess.

KDOS pairs it with [stockfish](#port-stockfish), which is such an engine. The desktop entry the
recipe writes starts the game as `chess-tui -e /usr/bin/stockfish`. It does so because chess-tui
has no default engine, and a game against the computer with none configured stops at "Chess engine
path not configured". A path given with `-e` is also written into the player's
`~/.config/chess-tui/config.toml`.

The build is the standard Rust recipe described in
[writing-ports.md](../../../../docs/kdos/05-developer/writing-ports.md#rust), with no switch of its
own. The crates, which are Rust's libraries, come from the vendor bundle described below.

## Notes

The crates are not downloaded at build time. `ports/fetch` runs `cargo vendor` against the release
and packs the result into `chess-tui-vendor-<version>.tar.xz`. That archive has a `sha256 =` line
in the recipe, which holds it to a known checksum like any other source. `build.sh` unpacks it and
builds with `--frozen --offline`, so the build uses no network (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

The default feature set is kept, and it is the sound. Moves play through the `rodio` crate, which
reaches ALSA, the Linux sound interface, through `cpal`. That makes
[alsa-lib](#port-alsa-lib) a dependency, and PipeWire answers the ALSA device.

The Lichess mode makes HTTPS requests through `reqwest` on rustls. The cryptography under rustls
is AWS-LC, compiled into the binary from the vendored `aws-lc-sys` crate. No package database sees
that copy, so it has a row in `src/system/kdos-tools/secdb/bundled.txt` that names its version.
When a bump of the vendor bundle moves the crate, the row changes in the same change (see
[Bundled copies](../../../../docs/kdos/03-architecture/packaging.md#bundled-copies)).

Only the Lichess mode and the TCP game need a network; the others work without one.
