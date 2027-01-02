## About

libpulse is the client half of [PulseAudio]{.idx}: its libraries, `pactl` and `pacat`. The server is
`pipewire-pulse`, which speaks the same protocol, so a program written for PulseAudio plays through
PipeWire; see [Audio](../../../../docs/kdos/03-architecture/session.md#audio).

## Flags

- `LDFLAGS="$LDFLAGS -lintl"` — name `libintl`, which the source does not look for; `-Dc_link_args`
  would replace the tree's `LDFLAGS` instead of adding to them.
- `-Ddaemon=false` — a second server would fight `pipewire-pulse` for the socket.
- `-Dglib=enabled` — build `libpulse-mainloop-glib`, which most graphical programs link.
- `-Dasyncns=disabled` — libasyncns is not a port.
- `-Dx11=disabled` — do not read the server address from X11 root-window properties.
- `-Doss-output=disabled` — `padsp` needs large-file symbol names that musl does not export.
- `-Dalsa=disabled`, and the other features `=disabled` — they belong to the server; they are named
  so that what is installed cannot change the package.
- `-Dbashcompletiondir=/usr/share/bash-completion/completions` — otherwise the directory depends on
  whether `bash-completion` is installed.

## Notes

- Without `-lintl` the first program fails to link: the `gettext` port's `libintl.h` renames
  `dgettext` to `libintl_dgettext`, which only the `libintl` port defines.
- Name each new option of a bump. One left on `auto` follows whatever is installed.
