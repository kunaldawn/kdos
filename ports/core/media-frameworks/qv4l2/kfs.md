## About

`qv4l2` tests a camera or other video device: every control, input and format, with a live picture.
`qvidcap` only shows the picture. They are the Qt programs of [v4l-utils](#port-v4l-utils), which is
built before any toolkit, so this port builds the same source again and keeps these two.

## Flags

- `-Dqv4l2=enabled`, `-Dqvidcap=enabled` — stop when Qt is missing; on `auto` they are skipped
  silently.
- `-Dbpf=disabled`, `-Dlibdvbv5=disabled`, `-Dv4l2-tracer=disabled` — parts that only v4l-utils
  ships.
- `-Dv4l-plugins=true`, and the other libv4l switches — the same values as in the v4l-utils recipe;
  keep the two equal.

## Notes

- The install goes to `stage/`, and `build.sh` copies only this port's files. Anything more would
  belong to v4l-utils, and kpkg refuses a file that two packages own.
- meson falls back to Qt 5 when Qt 6's Core5Compat is missing, so
  [qt6-qt5compat](#port-qt6-qt5compat) is in `depends` and the last line of `build.sh` checks the
  result.
