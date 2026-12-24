## About
rmpc is a music player that runs in a terminal. It is a client for [mpd](#port-mpd), the music
player daemon: mpd plays the music in the background, and rmpc is the screen you browse and
control it from. It is drawn with the ratatui library and can show album art in the terminal.

rmpc speaks mpd's protocol, so it attaches to a daemon that is already playing rather than
starting one. mpd is in `depends`, the recipe's list of the ports this one needs, because the
desktop entry plays the library mpd serves.

## Flags
- `RUSTFLAGS="-C target-feature=-crt-static"` — the tree-wide switch that links the program
  dynamically against musl, the C library of KDOS. Linked dynamically, the program loads the C
  library when it starts instead of carrying a copy inside itself. `CARGO_HOME` points cargo,
  Rust's build tool, at a directory inside the build tree. `CARGO_NET_OFFLINE=true` with
  `--frozen --offline` keeps every crate, as a Rust library is called, coming from the vendor
  bundle.
- `VERGEN_GIT_DESCRIBE` — set to `v<version>`, to give the program its version string. rmpc's
  `build.rs`, a build script cargo runs before compiling rmpc, asks git through the vergen crate
  for the `git describe` string. `rmpc version` and `rmpc debug-info` print that string, and the log
  records it at start. A release tarball has no git history to ask. vergen takes a value already
  in the environment; without one it puts the placeholder `VERGEN_IDEMPOTENT_OUTPUT` into the
  binary. `VERGEN_GIT_SHA` is set the same way, but `build.rs` asks vergen for the describe string
  alone, so nothing reads it.

## Notes
The vendor bundle, `rmpc-vendor-<version>.tar.xz`, holds the source of every crate rmpc depends
on, so the build needs no network. It is `cargo vendor` run by `ports/fetch`
(`vendoring = rust`) and held to its own `sha256 =` line; see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

The manual page and the bash, fish and zsh completions are not in the tarball. `build.rs`
generates them into `target/man` and `target/completions` during the build, and `build.sh`
installs them from there.

The desktop entry, the file that describes a program to the application menu, is KDOS's own. It
is `NoDisplay=true`, so Start does not list it. The reason is that rmpc exits at once when no mpd
is running, and the session starts mpd only once an `mpd.conf` exists, which the image does not
ship. The entry sets `Terminal=true`, so it opens in the session's terminal, Konsole, which draws
the album art with the kitty graphics protocol.

`Meta+Shift+U` does not use this entry. The KDOS run-or-raise shortcuts
(`kwin-script-kdos-runraise`) raise a running rmpc, or start one through their own launcher,
`konsole --hold -p tabtitle=rmpc -e rmpc`.

rmpc reaches mpd through `MPD_HOST`, an environment variable that names where mpd listens.
`/etc/profile.d/45-mpd.sh` sets it to the socket the mpd user service serves,
`$XDG_RUNTIME_DIR/mpd/socket`, so rmpc needs no configuration file of its own.

rmpc's visualiser pane runs `cava`, which is not a port, so that pane draws nothing (see
[Features whose library has no port](../../../../docs/kdos/06-reference/known-gaps.md#features-whose-library-has-no-port)).
