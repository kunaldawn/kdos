## About
rmpc is a terminal client for [mpd](#port-mpd), the music player daemon, drawn with the ratatui
library and able to show album art in the terminal. It speaks mpd's protocol, so it attaches to a
daemon that is already playing rather than starting one; mpd is in `depends` because the desktop
entry plays the library mpd serves.

## Flags
- `RUSTFLAGS="-C target-feature=-crt-static"` — the tree-wide switch that links the program
  dynamically against musl. `CARGO_HOME` points cargo at a directory inside the build tree, and
  `CARGO_NET_OFFLINE=true` with `--frozen --offline` keeps every crate coming from the vendor
  bundle.
- `VERGEN_GIT_DESCRIBE` — set to `v<version>`. rmpc's `build.rs` asks git, through the vergen
  crate, for the `git describe` string that `rmpc version` and `rmpc debug-info` print and the log
  records at start, and a release tarball has no git history. vergen takes a value already in the
  environment; without one it puts the placeholder `VERGEN_IDEMPOTENT_OUTPUT` into the binary.
  `VERGEN_GIT_SHA` is set the same way, but `build.rs` asks vergen for the describe string alone,
  so nothing reads it.

## Notes
The vendor bundle, `rmpc-vendor-<version>.tar.xz`, is `cargo vendor` run by `ports/fetch`
(`vendoring = rust`) and held to its own `sha256 =` line; see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

The manual page and the bash, fish and zsh completions are not in the tarball: `build.rs` generates
them into `target/man` and `target/completions` during the build, and `build.sh` installs them from
there.

The desktop entry is KDOS's own. It is `NoDisplay=true`: rmpc exits at once when no mpd is
running, and the session starts mpd only once an `mpd.conf` exists, which the image does not ship,
so Start does not list it. The entry sets `Terminal=true`, so it opens in the session's terminal,
Konsole, which draws the album art with the kitty graphics protocol.

`Meta+Shift+U` does not use this entry: the KDOS run-or-raise shortcuts
(`kwin-script-kdos-runraise`) raise a running rmpc, or start one through their own launcher,
`konsole --hold -p tabtitle=rmpc -e rmpc`.

rmpc reaches mpd through `MPD_HOST`, which `/etc/profile.d/45-mpd.sh` sets to the socket the mpd
user service serves, `$XDG_RUNTIME_DIR/mpd/socket`, so it needs no configuration file of its own.

rmpc's visualiser pane runs `cava`, which is not a port, so that pane draws nothing (see
[Features whose library has no port](../../../../docs/kdos/06-reference/known-gaps.md#features-whose-library-has-no-port)).
