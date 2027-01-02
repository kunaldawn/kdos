## About

rmpc is a terminal client for [mpd](#port-mpd), with album art. It starts no daemon: it joins the
one `MPD_HOST` names, which `/etc/profile.d/45-mpd.sh` sets to the user service's socket.

## Flags

- `VERGEN_GIT_DESCRIBE` — The version string. Without git or this variable, `rmpc version` prints
  `VERGEN_IDEMPOTENT_OUTPUT`.

## Notes

The manual page and the completions are not in the tarball. `build.rs` writes them under `target/`,
and `build.sh` installs them from there.

The desktop entry is `NoDisplay=true`: rmpc exits at once when no mpd runs, and none does until an
`mpd.conf` exists. `Meta+Shift+U` starts it without the entry.

The visualiser pane is empty, because `cava` is not a port.
